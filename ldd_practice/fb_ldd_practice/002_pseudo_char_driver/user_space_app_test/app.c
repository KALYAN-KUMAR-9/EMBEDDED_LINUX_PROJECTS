#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<fcntl.h>
#include<unistd.h>

char write_buf[512] = "Synopsys is the leader in engineering solutions from silicon to systems, enabling customers to rapidly innovate AI-powered products. We deliver industry-leading silicon design, IP, simulation and analysis solutions, and design services. We partner closely with our customers across a wide range of industries to maximize their R&D capability and productivity, powering innovation today that ignites the ingenuity of tomorrow.";
char read_buf[512];

int main(void)
{
	printf("PCD driver application has started\n");
	
	int fd;
	char option;
	fd = open("/dev/pcd_dev", O_RDWR);

	if(fd<0){
		printf("Failed to open /dev/pcd_dev device\n");
		printf("File descriptor value = %d\n", fd);
		return fd;
	}

	printf("File descriptor value = %d\n", fd);

	while(1){
		printf("****************Please enter the option*************\n");
		printf("		1. Write		            \n");
		printf("		2. Read				    \n");
		printf("		3. llseek			    \n");
		printf("		4. Exit				    \n");

		scanf(" %c", &option);
		printf("Your Option = %c\n", option);

		switch(option){
			case '1':
				printf("Enter the string to write into the driver\n");
				printf("Data Writing ...");

     	                        write(fd,write_buf,strlen(write_buf));
				printf("Done!\n");
				break;

			case '2':
				printf("Data Reading ...");
				read(fd,read_buf,512);
				printf("Done!\n\n");
				printf("Data = %s\n\n", read_buf);
				break;
			case '3':
				lseek(fd, 0, SEEK_SET);
				printf("f_pos set to 0\n");
				break;
			case '4':
				memset(read_buf, 0, sizeof(read_buf));
                                close(fd);
                                exit(1);
                                break;

			default:
                                printf("Enter Valid option = %c\n",option);
                                break;
		}
	}
	close(fd);
}

