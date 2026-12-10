#include "asm-generic/errno-base.h"
#include <linux/miscdevice.h>
#include <linux/gfp_types.h>

MODULE_AUTHOR("Lorenzo Mugnaioli, Luca Abeni");
MODULE_DESCRIPTION("Test for misc devices allocations");
MODULE_LICENSE("GPL");

struct my_list_elem {
	struct list_head l_head;
	char *string;
	ssize_t len;
};

static LIST_HEAD(allocs);

ssize_t my_read(struct file *file, char __user *buf, size_t len, loff_t *ppos);

static int my_open(struct inode *inode, struct file *file)
{
	printk("Device aperto\n");
	return 0;
}

static int my_close(struct inode *inode, struct file *file)
{
	printk("Device chiuso\n");
	return 0;
}

ssize_t my_read(struct file *file, char __user *buf, size_t len, loff_t *ppos)
{
	if (list_empty(&allocs)) {
		return 0;
	}

	struct my_list_elem *cur =
		list_first_entry(&allocs, typeof(*cur), l_head);

	ssize_t res = cur->len;
	if (len < cur->len) {
		res = len;
	}

	int err = copy_to_user(buf, cur->string, res);
	if (err) {
		return -EFAULT;
	}

	list_del(&cur->l_head);
	kfree(cur->string);
	kfree(cur);

	return res;
}

static ssize_t my_write(struct file *file, const char __user *buf, size_t count,
			loff_t *ppos)
{
	ssize_t ret = 0;
	struct my_list_elem *new = kmalloc(sizeof(typeof(*new)), GFP_KERNEL);
	if (!new) {
		ret = -ENOMEM;
		goto error;
	}

	new->string = kmalloc(count, GFP_KERNEL);
	printk("Richiesti %lu byte", count);
	if (!new->string) {
		ret = -ENOMEM;
		goto error2;
	}

	int err = copy_from_user(new->string, buf, count);
	if (err) {
		ret = -EFAULT;
		goto error3;
	}
	new->len = count;
	list_add_tail(&new->l_head, &allocs);
	ret = count;
	return ret;

error3:
	kfree(new->string);
error2:
	kfree(new);
error:
	return ret;
}

static struct file_operations my_fops = {
	.owner = THIS_MODULE,
	.read = my_read,
	.open = my_open,
	.release = my_close,
	.write = my_write,
#if 0
	.poll = my_poll,
	.fasync = my_fasync,
#endif
};

static struct miscdevice test_device = { MISC_DYNAMIC_MINOR, "test", &my_fops };

static int testmodule_init(void)
{
	int res;

	res = misc_register(&test_device);

	printk("Misc Register returned %d\n", res);

	return 0;
}

static void testmodule_exit(void)
{
	misc_deregister(&test_device);
}

module_init(testmodule_init);
module_exit(testmodule_exit);
