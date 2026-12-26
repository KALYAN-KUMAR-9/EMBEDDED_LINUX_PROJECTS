#include<linux/module.h>
#include<linux/init.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/uaccess.h>

#define DEV_MEM_SIZE 512

#undef pr_fmt
#define pr_fmt(fmt) "%s :" fmt,__func__

/*pseudo char device memory*/
char device_buff[DEV_MEM_SIZE];

/*This variable is for device number*/
dev_t device_number;

/*cdev variable*/
struct cdev pcd_cdev;

static loff_t pcd_llseek (struct file *filp, loff_t offset, int whence)
{
	loff_t temp;

	pr_info("pcd driver llseek requested\n");
	pr_info("current file position: %lld\n", filp->f_pos);
	
	switch(whence)
	{
		case SEEK_SET:
			if((offset > DEV_MEM_SIZE) || (offset < 0))
				return -EINVAL;
			filp->f_pos = offset;
			break;
		case SEEK_CUR:
			temp = (filp->f_pos + offset);
			if((temp > DEV_MEM_SIZE) || (temp < 0))
				return -EINVAL;
			filp->f_pos += temp;
			break;
		case SEEK_END:
			temp = (DEV_MEM_SIZE + offset);

			if((temp > DEV_MEM_SIZE) || (temp < 0))
				return -EINVAL;
			filp->f_pos = temp;
			break;
		default:
			return -EINVAL;
	}
	pr_info("Updated file position: %lld\n", filp->f_pos);

	return filp->f_pos;
}

static ssize_t pcd_read (struct file *filp, char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("pcd driver read requested: %zu bytes\n",count);
	pr_info("current file position:  %lld\n", *f_pos);

	/*Adjust the count when requested memory exceeds*/
	if((*f_pos + count) > DEV_MEM_SIZE){
		count = DEV_MEM_SIZE - *f_pos;
	}

	/*copy to user */
	if(copy_to_user(buff, &device_buff[*f_pos],count)){
		return -EFAULT;
	}

	/*update the current file position*/
	*f_pos += count;

	/*update the status of updated file position and number of bytes successfully read*/
	pr_info("Number of bytes successfully read: %zu\n", count);
	pr_info("updted file position: %lld\n", *f_pos);
	
	return count;
}

static ssize_t pcd_write (struct file *filp, const char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("pcd driver write requested: %zu bytes\n",count);
        pr_info("current file position:  %lld\n", *f_pos);

        /*Adjust the count when requested memory exceeds*/
        if((*f_pos + count) > DEV_MEM_SIZE){
                count = DEV_MEM_SIZE - *f_pos;
        }

	if(!count)
		return -ENOMEM;

        /*copy from user */
        if(copy_from_user(&device_buff[*f_pos],buff,count)){
                return -EFAULT;
        }

        /*update the current file position*/
        *f_pos += count;

        /*update the status of updated file position and number of bytes successfully written*/
        pr_info("Number of bytes successfully written: %zu\n", count);
        pr_info("updted file position: %lld\n", *f_pos);

        return count;
}

static int pcd_open (struct inode *p_inode, struct file *filp)
{
	pr_info("pcd driver open was successfull\n");

	return 0;
}

static int pcd_release (struct inode *p_inode, struct file *filp)
{
	pr_info("pcd driver close was successfull\n");

	return 0;
}

/*Initialize file operations for pcd driver*/
struct file_operations pcd_fops = 
{
	.owner	 	= THIS_MODULE,
	.open   	= pcd_open,
	.release 	= pcd_release,
	.write		= pcd_write,
	.read		= pcd_read,
	.llseek		= pcd_llseek
};

/*Create a class structure pointer variable*/
struct class *class_pcd;

/*Create a device structure pointer variable*/
struct device *pcd_device;

static int __init pcd_driver_init(void)
{
	/*1. Dynamically allocate device number*/
	alloc_chrdev_region(&device_number,0,1,"pcd_devices");
	pr_info("Device number: <major> : <monior> = %d:%d\n", MAJOR(device_number), MINOR(device_number));

	/*2. Initialize the cdev structure and fops with cdev_init function*/
	cdev_init(&pcd_cdev,&pcd_fops);
	
	pcd_cdev.owner = THIS_MODULE;

	/*3. Register a device (cdev) with VFS*/
	cdev_add(&pcd_cdev, device_number, 1);
	
	/*4. Create device class under /sys/class/ */
	/*class_pcd = class_create(THIS_MODULE, "pcd_class");*/ /*use this api call for 5.10.168 kernel version of target*/
	class_pcd = class_create("pcd_class"); /*This macro call is for changed in kernel 7.0.0 */

	/*5. Populate the sysfs with device information or device file creation*/
	pcd_device = device_create(class_pcd, NULL, device_number, NULL, "pcd");

	
	pr_info("pcd driver registered successfully\n");
	return 0;
}

static void __exit pcd_driver_cleanup(void)
{
	device_destroy(class_pcd, device_number);

	class_destroy(class_pcd);

	cdev_del(&pcd_cdev);

	unregister_chrdev_region(device_number, 1);

	pr_info("pcd driver unregistered successfully\n");
}

module_init(pcd_driver_init);
module_exit(pcd_driver_cleanup);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("kALYAN KUMAR");
MODULE_DESCRIPTION("It is simple pesudo character driver");
