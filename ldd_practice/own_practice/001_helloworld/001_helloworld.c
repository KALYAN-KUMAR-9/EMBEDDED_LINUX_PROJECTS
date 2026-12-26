#include<linux/module.h>
#include<linux/init.h>

static int __init helloworld_init(void)
{
	pr_info("own module hello world init call\n");
	return 0;
}	

static void __exit helloworld_exit(void)
{
	pr_info("own module hello world exit call\n");

}

module_init(helloworld_init);
module_exit(helloworld_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("KALYAN KUMAR");
MODULE_DESCRIPTION("It is a simple driver");

