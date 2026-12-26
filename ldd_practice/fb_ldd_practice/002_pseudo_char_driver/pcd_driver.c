#include<linux/module.h>
#include<linux/fs.h>
#include<linux/cdev.h>
#include<linux/device.h>
#include<linux/kdev_t.h>
#include<linux/printk.h>
#include<linux/uaccess.h>

#undef pr_fmt
#define pr_fmt(fmt) "%s: "fmt,__func__

#define DEV_MEM_SIZE	512

/*pseudo device memory*/
char device_buffer[DEV_MEM_SIZE];

/*This is used to store the device number*/
dev_t device_number;

/*Create Cdev variable*/
struct cdev pcd_cdev;

/*create class pointer variable*/
struct class *pcd_class;

/*create a device pointer variable*/
struct device *pcd_device;

static loff_t pcd_llseek (struct file *filep, loff_t off_set, int whence)
{
	pr_info("pcd llseek function requested\n");
	pr_info("current file pointer position: %lld\n", filep->f_pos);

	switch(whence){
		loff_t temp;

		case SEEK_SET:
			if((off_set > DEV_MEM_SIZE) || (off_set < 0)){
				return -EINVAL;
			}
			
			filep->f_pos = off_set;
			break;

		case SEEK_CUR:
			temp = filep->f_pos + off_set;
			if((temp > DEV_MEM_SIZE) || (temp < 0)){
				return -EINVAL;
			}
			
			filep->f_pos = temp;
			break;

		case SEEK_END:
			temp = ((DEV_MEM_SIZE-1) + off_set);
			if((temp > DEV_MEM_SIZE) || (temp < 0)){
				return -EINVAL;
			}
			filep->f_pos = temp;;
			break;
		default:
			return -EINVAL;
			break;
		}
	pr_info("updated file pointer position: %lld\n", filep->f_pos);

	return filep->f_pos;
}
static ssize_t pcd_read (struct file *filep, char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("pcd read function requested %zu  bytes\n", count);
	pr_info("Current file position = %lld\n", *f_pos);
	
	if (*f_pos < 0)
		return -EINVAL;

	/*Adjust the count*/
	if(((*f_pos)+count) > DEV_MEM_SIZE){
		count = DEV_MEM_SIZE - (*f_pos);
	}

	/*copy to user*/
	if(copy_to_user(buff, &device_buffer[*f_pos],count)){
		return -EFAULT;
	}

	/*update the current f_pos value*/
	*f_pos += count;
	
	pr_info("Number of bytes successfully read = %zu\n", count);

	pr_info("Updated f_pos value = %lld\n", *f_pos);

	/*Return the number of bytes which have been successfully read*/
	return count;
}
static ssize_t pcd_write (struct file *filep, const char __user *buff, size_t count, loff_t *f_pos)
{
	pr_info("pcd write function requestd %zu bytes\n", count);
	pr_info("Current file position = %lld\n", *f_pos);

	if (*f_pos < 0)
		return -EINVAL;

	/*Adjust the count*/
	if(((*f_pos)+count) > DEV_MEM_SIZE){
		count = DEV_MEM_SIZE - (*f_pos);
	}

	if(count == 0){
		pr_err("No Space left in this device\n");
		return -ENOMEM;
	}

	/*copy from user*/
	if(copy_from_user(&device_buffer[*f_pos],buff,count)){
		return -EFAULT;
	}

	/*update the current f_pos value*/
	*f_pos += count;
	
	pr_info("Number of bytes successfully written = %zu\n", count);

	pr_info("Updated f_pos value = %lld\n", *f_pos);

	/*Return the number of bytes which have been successfully written*/
	return count;
}
static int pcd_release (struct inode *inodep, struct file *filep)
{
	pr_info("pcd release function requested\n");
	return 0;
}
static int pcd_open (struct inode *inodep, struct file *filep)
{
	pr_info("pcd open function requested\n");
	return 0;
}

/*Create file operations variable*/
struct file_operations pcd_fops = 
{
	.open = pcd_open,
	.release = pcd_release,
	.write = pcd_write,
	.read = pcd_read,
	.llseek = pcd_llseek,
	.owner = THIS_MODULE
};	

static int __init pcd_module_init(void)
{
	int err_ret_sts;

	/*1. Dynamically allocate device number*/
	err_ret_sts = alloc_chrdev_region(&device_number,0,1,"pcd_device");
	/*device_number = MKDEV(89,0);
	err_ret_sts = register_chrdev_region(device_number,1,"i2c dev number")*/;/*This static device number allocation is for error handling test*/

	if(err_ret_sts < 0){
		pr_err("Device numebr creation failed\n");
		pr_info("device creation requested error code is = %d\n", err_ret_sts);
		goto dev_creation_fail;
	}
	pr_info("Device Number <Major> : <Minor> %d : %d created\n", MAJOR(device_number), MINOR(device_number));
 
	/*2. initialize the cdev stucture with file operations*/
	cdev_init(&pcd_cdev, &pcd_fops);

	pcd_cdev.owner = THIS_MODULE;
	
	/*3. Register a device(cdev structure) wih VFS*/
	/*device_number = MKDEV(89,0);*/ /*This i2c device number added for error handling test purpose */
	err_ret_sts = cdev_add(&pcd_cdev, device_number, 1);

	if(err_ret_sts < 0){
		pr_info("cdev_add requested error code is = %d\n", err_ret_sts);
		pr_err("Register device with Cdev_add is failed\n");
		goto unreg_chrdev;
	}

	pr_info("character device added to VFS\n");

	/*4. Create class for the device under /sys/class */
	/*pcd_class = class_create(THIS_MODULE, "pcd_class");*/ /*This API is fine to use at kernel version 5.10.168*/
	pcd_class = class_create("pcd_class"); /*This API to be used at kernel version 7.0.0-38-generic PC */
	
	/*pcd_class = ERR_PTR(-ENOMEM);*/ /*This error code used for pcd_class error handling test*/

	if(IS_ERR(pcd_class)){
		pr_err("device class creation failed\n");
		err_ret_sts = PTR_ERR(pcd_class);
		pr_info("class create requested error code is = %d\n", err_ret_sts);
		goto cdev_delete;
	}
	pr_info("Device class has created with address: %p\n", pcd_class);

	/*device_number = MKDEV(89,0);*/ /*device number overwritten with i2c device number which is already exist. This is used for test similation pupose of error handling*/

	/*device_number = MKDEV(239,0);*/ /*device number overwritten with available device number which is already not exist. This is used for test similation pupose of error handlingand device creation*/
	
	/*5. populate the sysfs with device information and create device file under /dev directory*/
	pcd_device = device_create(pcd_class, NULL, device_number, NULL, "pcd_dev");
	
	/*pcd_device = ERR_PTR(-EINVAL);*/ /*This error code is used for pcd_device error handling test*/

	if(IS_ERR(pcd_device)){
		pr_err("Device creation has failed\n");
		err_ret_sts = PTR_ERR(pcd_device);
		pr_info("Device create requested error code is = %d\n", err_ret_sts);
		goto class_del;
	}

	pr_info("pcd module initialization is successfull\n");

	return 0;

class_del:
	class_destroy(pcd_class);
	pr_info("class_destroy api called due to error\n");

cdev_delete:
	cdev_del(&pcd_cdev);
	pr_info("cdev_del api called due to error\n");

unreg_chrdev:
	unregister_chrdev_region(device_number, 1);
	pr_info("unregister_chrdev_region api called due to error\n");

dev_creation_fail:
	pr_info("pcd module initialization is failed\n");
	return err_ret_sts;

}

static void __exit pcd_module_cleanup(void)
{
	device_destroy(pcd_class, device_number);

	class_destroy(pcd_class);

	cdev_del(&pcd_cdev);

	unregister_chrdev_region(device_number, 1);

	pr_info("pcd module unloaded\n");
}

module_init(pcd_module_init);
module_exit(pcd_module_cleanup);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("KALYAN KUMAR");
MODULE_DESCRIPTION("A Sample peudo character driver");
MODULE_VERSION("0.1.0");
