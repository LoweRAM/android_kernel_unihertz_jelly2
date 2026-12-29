// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal shmem-backed /dev/ashmem driver for Android userspace compatibility
 * on Linux 7.3 (where drivers/staging/android/ashmem.c has been removed).
 *
 * Implements the standard ashmem UAPI ioctls (including 32-bit compat) on top
 * of shmem_file_setup(). Pin/unpin tracking treats regions as always pinned
 * (ASHMEM_NOT_PURGED / ASHMEM_IS_PINNED) since modern Android relies on memfd
 * and does not require ashmem shrinker eviction.
 */

#define pr_fmt(fmt) "ashmem: " fmt

#include <linux/compat.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/ioctl.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/mman.h>
#include <linux/mutex.h>
#include <linux/security.h>
#include <linux/shmem_fs.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/uio.h>

#define ASHMEM_NAME_LEN		256
#define ASHMEM_NAME_DEF		"dev/ashmem"
#define ASHMEM_NAME_PREFIX	"dev/ashmem/"
#define ASHMEM_NAME_PREFIX_LEN	(sizeof(ASHMEM_NAME_PREFIX) - 1)
#define ASHMEM_FULL_NAME_LEN	(ASHMEM_NAME_LEN + ASHMEM_NAME_PREFIX_LEN)
#define PROT_MASK		(PROT_EXEC | PROT_READ | PROT_WRITE)

#define ASHMEM_NOT_PURGED	0
#define ASHMEM_IS_PINNED	1

struct ashmem_pin {
	__u32 offset;
	__u32 len;
};

#define __ASHMEMIOC		0x77

#define ASHMEM_SET_NAME		_IOW(__ASHMEMIOC, 1, char[ASHMEM_NAME_LEN])
#define ASHMEM_GET_NAME		_IOR(__ASHMEMIOC, 2, char[ASHMEM_NAME_LEN])
#define ASHMEM_SET_SIZE		_IOW(__ASHMEMIOC, 3, size_t)
#define ASHMEM_GET_SIZE		_IO(__ASHMEMIOC, 4)
#define ASHMEM_SET_PROT_MASK	_IOW(__ASHMEMIOC, 5, unsigned long)
#define ASHMEM_GET_PROT_MASK	_IO(__ASHMEMIOC, 6)
#define ASHMEM_PIN		_IOW(__ASHMEMIOC, 7, struct ashmem_pin)
#define ASHMEM_UNPIN		_IOW(__ASHMEMIOC, 8, struct ashmem_pin)
#define ASHMEM_GET_PIN_STATUS	_IO(__ASHMEMIOC, 9)
#define ASHMEM_PURGE_ALL_CACHES	_IO(__ASHMEMIOC, 10)
#define ASHMEM_GET_FILE_ID	_IOR(__ASHMEMIOC, 11, unsigned long)

#ifdef CONFIG_COMPAT
#define COMPAT_ASHMEM_SET_SIZE		_IOW(__ASHMEMIOC, 3, compat_size_t)
#define COMPAT_ASHMEM_SET_PROT_MASK	_IOW(__ASHMEMIOC, 5, compat_ulong_t)
#define COMPAT_ASHMEM_GET_FILE_ID	_IOR(__ASHMEMIOC, 11, compat_ulong_t)
#endif

struct ashmem_area {
	struct mutex lock;
	char name[ASHMEM_FULL_NAME_LEN];
	struct file *file;
	size_t size;
	unsigned long prot_mask;
};

static inline unsigned long calc_vm_may_flags(unsigned long prot)
{
	return _calc_vm_trans(prot, PROT_READ,  VM_MAYREAD) |
	       _calc_vm_trans(prot, PROT_WRITE, VM_MAYWRITE) |
	       _calc_vm_trans(prot, PROT_EXEC,  VM_MAYEXEC);
}

static inline unsigned long calc_vm_prot_bits_local(unsigned long prot)
{
	return _calc_vm_trans(prot, PROT_READ,  VM_READ) |
	       _calc_vm_trans(prot, PROT_WRITE, VM_WRITE) |
	       _calc_vm_trans(prot, PROT_EXEC,  VM_EXEC);
}

static int ashmem_open(struct inode *inode, struct file *file)
{
	struct ashmem_area *asma;

	asma = kzalloc(sizeof(*asma), GFP_KERNEL);
	if (!asma)
		return -ENOMEM;

	mutex_init(&asma->lock);
	memcpy(asma->name, ASHMEM_NAME_PREFIX, ASHMEM_NAME_PREFIX_LEN);
	asma->prot_mask = PROT_MASK;
	file->private_data = asma;

	return 0;
}

static int ashmem_release(struct inode *inode, struct file *file)
{
	struct ashmem_area *asma = file->private_data;

	if (asma->file)
		fput(asma->file);
	kfree(asma);
	return 0;
}

static ssize_t ashmem_read_iter(struct kiocb *iocb, struct iov_iter *iter)
{
	struct ashmem_area *asma = iocb->ki_filp->private_data;
	ssize_t ret;

	mutex_lock(&asma->lock);
	if (!asma->file) {
		ret = 0;
		goto out;
	}
	get_file(asma->file);
	mutex_unlock(&asma->lock);

	ret = vfs_iter_read(asma->file, iter, &iocb->ki_pos, 0);
	fput(asma->file);
	return ret;

out:
	mutex_unlock(&asma->lock);
	return ret;
}

static loff_t ashmem_llseek(struct file *file, loff_t offset, int origin)
{
	struct ashmem_area *asma = file->private_data;
	loff_t ret;

	mutex_lock(&asma->lock);
	if (asma->size == 0) {
		mutex_unlock(&asma->lock);
		return -EINVAL;
	}
	if (!asma->file) {
		mutex_unlock(&asma->lock);
		return -EBADF;
	}
	ret = vfs_llseek(asma->file, offset, origin);
	if (ret >= 0)
		file->f_pos = asma->file->f_pos;
	mutex_unlock(&asma->lock);
	return ret;
}

static int ashmem_mmap(struct file *file, struct vm_area_struct *vma)
{
	struct ashmem_area *asma = file->private_data;
	int ret = 0;

	mutex_lock(&asma->lock);

	if (unlikely(!asma->size)) {
		ret = -EINVAL;
		goto out;
	}

	if (unlikely((vma->vm_flags & ~calc_vm_prot_bits_local(asma->prot_mask)) &
		     (VM_READ | VM_WRITE | VM_EXEC))) {
		ret = -EPERM;
		goto out;
	}
	vm_flags_clear(vma, ~calc_vm_may_flags(asma->prot_mask) &
		       (VM_MAYREAD | VM_MAYWRITE | VM_MAYEXEC));

	if (!asma->file) {
		char *name = ASHMEM_NAME_DEF;
		struct file *vmfile;
		int len;

		if (asma->name[ASHMEM_NAME_PREFIX_LEN] != '\0')
			name = asma->name;

		len = strlen(name);
		if (len > ASHMEM_FULL_NAME_LEN - 1)
			asma->name[ASHMEM_FULL_NAME_LEN - 1] = '\0';

		vmfile = shmem_file_setup(name, asma->size,
					  (vma->vm_flags & VM_NORESERVE) ?
					  mk_vma_flags(VMA_NORESERVE_BIT) :
					  EMPTY_VMA_FLAGS);
		if (IS_ERR(vmfile)) {
			ret = PTR_ERR(vmfile);
			goto out;
		}
		vmfile->f_mode |= FMODE_LSEEK;
		asma->file = vmfile;
	}
	get_file(asma->file);

	if (vma->vm_flags & VM_SHARED) {
		ret = shmem_zero_setup(vma);
		if (ret) {
			fput(asma->file);
			goto out;
		}
	} else {
		vma_set_anonymous(vma);
	}

	vma_set_file(vma, asma->file);
	/* vma_set_file() took a reference, release ours */
	fput(asma->file);

out:
	mutex_unlock(&asma->lock);
	return ret;
}

static int set_name(struct ashmem_area *asma, void __user *name)
{
	char local_name[ASHMEM_NAME_LEN];
	int ret = 0;

	if (strncpy_from_user(local_name, name, ASHMEM_NAME_LEN - 1) < 0)
		return -EFAULT;
	local_name[ASHMEM_NAME_LEN - 1] = '\0';

	mutex_lock(&asma->lock);
	if (unlikely(asma->file)) {
		ret = -EINVAL;
		goto out;
	}
	strscpy(asma->name + ASHMEM_NAME_PREFIX_LEN, local_name,
		ASHMEM_NAME_LEN);
out:
	mutex_unlock(&asma->lock);
	return ret;
}

static int get_name(struct ashmem_area *asma, void __user *name)
{
	char local_name[ASHMEM_NAME_LEN];
	int len;

	mutex_lock(&asma->lock);
	if (asma->name[ASHMEM_NAME_PREFIX_LEN] != '\0')
		len = strscpy(local_name, asma->name + ASHMEM_NAME_PREFIX_LEN,
			      ASHMEM_NAME_LEN);
	else
		len = strscpy(local_name, ASHMEM_NAME_DEF, ASHMEM_NAME_LEN);
	mutex_unlock(&asma->lock);

	if (len < 0)
		len = ASHMEM_NAME_LEN - 1;
	if (copy_to_user(name, local_name, len + 1))
		return -EFAULT;
	return 0;
}

static int set_prot_mask(struct ashmem_area *asma, unsigned long prot)
{
	int ret = 0;

	mutex_lock(&asma->lock);
	if (unlikely((asma->prot_mask & prot) != prot)) {
		ret = -EINVAL;
		goto out;
	}
	asma->prot_mask = prot;
out:
	mutex_unlock(&asma->lock);
	return ret;
}

static long ashmem_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	struct ashmem_area *asma = file->private_data;
	long ret = -ENOTTY;

	switch (cmd) {
	case ASHMEM_SET_NAME:
		ret = set_name(asma, (void __user *)arg);
		break;
	case ASHMEM_GET_NAME:
		ret = get_name(asma, (void __user *)arg);
		break;
	case ASHMEM_SET_SIZE:
		mutex_lock(&asma->lock);
		if (!asma->file && !asma->size) {
			asma->size = (size_t)arg;
			ret = 0;
		} else {
			ret = -EINVAL;
		}
		mutex_unlock(&asma->lock);
		break;
	case ASHMEM_GET_SIZE:
		ret = asma->size;
		break;
	case ASHMEM_SET_PROT_MASK:
		ret = set_prot_mask(asma, arg);
		break;
	case ASHMEM_GET_PROT_MASK:
		ret = asma->prot_mask;
		break;
	case ASHMEM_PIN:
	case ASHMEM_UNPIN:
		ret = ASHMEM_NOT_PURGED;
		break;
	case ASHMEM_GET_PIN_STATUS:
		ret = ASHMEM_IS_PINNED;
		break;
	case ASHMEM_PURGE_ALL_CACHES:
		ret = 0;
		break;
	case ASHMEM_GET_FILE_ID:
		mutex_lock(&asma->lock);
		if (!asma->file) {
			ret = -EINVAL;
		} else {
			unsigned long id = (unsigned long)file_inode(asma->file)->i_ino;

			if (copy_to_user((void __user *)arg, &id, sizeof(id)))
				ret = -EFAULT;
			else
				ret = 0;
		}
		mutex_unlock(&asma->lock);
		break;
	}

	return ret;
}

#ifdef CONFIG_COMPAT
static long compat_ashmem_ioctl(struct file *file, unsigned int cmd,
				unsigned long arg)
{
	switch (cmd) {
	case COMPAT_ASHMEM_SET_SIZE:
		cmd = ASHMEM_SET_SIZE;
		break;
	case COMPAT_ASHMEM_SET_PROT_MASK:
		cmd = ASHMEM_SET_PROT_MASK;
		break;
	case COMPAT_ASHMEM_GET_FILE_ID:
		{
			struct ashmem_area *asma = file->private_data;
			compat_ulong_t id;

			mutex_lock(&asma->lock);
			if (!asma->file) {
				mutex_unlock(&asma->lock);
				return -EINVAL;
			}
			id = (compat_ulong_t)file_inode(asma->file)->i_ino;
			mutex_unlock(&asma->lock);
			if (copy_to_user((void __user *)arg, &id, sizeof(id)))
				return -EFAULT;
			return 0;
		}
	}
	return ashmem_ioctl(file, cmd, arg);
}
#endif

static const struct file_operations ashmem_fops = {
	.owner = THIS_MODULE,
	.open = ashmem_open,
	.release = ashmem_release,
	.read_iter = ashmem_read_iter,
	.llseek = ashmem_llseek,
	.mmap = ashmem_mmap,
	.unlocked_ioctl = ashmem_ioctl,
#ifdef CONFIG_COMPAT
	.compat_ioctl = compat_ashmem_ioctl,
#endif
};

static struct miscdevice ashmem_misc = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "ashmem",
	.fops = &ashmem_fops,
	.mode = 0666,
};

static int __init ashmem_init(void)
{
	int ret = misc_register(&ashmem_misc);

	if (ret) {
		pr_err("failed to register misc device: %d\n", ret);
		return ret;
	}
	pr_info("initialized (shmem-backed)\n");
	return 0;
}
device_initcall(ashmem_init);
