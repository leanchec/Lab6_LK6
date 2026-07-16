// SPDX-License-Identifier: GPL-2.0-only
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/uaccess.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/string.h>

static dev_t lkcamp_dev; // Holds the major and minor number for our driver
static struct cdev lkcamp_cdev; // Char device. Holds fops and device number

// Possible states for the driver
enum driver_state {
    STATUS_OFF = 0,
    STATUS_ON  = 1,
};

static int rot = 0;
//max string size is 38, 2 spaces are reserved for \n and \0
static char encrypted[40] = "nothing here\n\0";

static ssize_t lkcamp_read(struct file *file, char __user *buf, size_t size,
               loff_t *ppos)
{
    // Return the string corresponding to the current driver state
    return simple_read_from_buffer(buf, size, ppos, encrypted, strlen(encrypted));
}

static ssize_t lkcamp_write(struct file *file, const char __user *buf,
                size_t size, loff_t *ppos)
{
    char value[40] = "";
    if(size>40){
        return -EFAULT;
    }

    // Copy the first character written to this device to 'value'
    if (copy_from_user(value, buf, size))
        return -EFAULT; // Something went very wrong


    //if the input is something like "15\n" the driver assume it is talking about rot
    if(size<=3 && '0' <= value[0] && value[0] <= '9' && (('0' <= value[1] && value[1] <= '9') || value[1] == '\n')){
        rot = value[0] - '0';
        if('0' <= value[1] && value[1] <= '9')rot = (10*rot + value[1] - '0')%26;
        return size;
    }

    for(int i=0; i<size; i++){
        if('a' <= value[i] && value[i] <= 'z'){
            encrypted[i] = 'a' + (value[i] - 'a' + rot) % 26;
        }
        else if('A' <= value[i] && value[i] <= 'Z'){
            encrypted[i] = 'A' + (value[i] - 'A' + rot) % 26;
        }
        else encrypted[i] = value[i];
    }

    int pos = size;

    //string doesn't end with '\n'
    if(encrypted[size-1] != '\n'){
        if(pos>38)pos=38;
        encrypted[pos] = '\n';
        pos++;
    }
    if(pos>39)pos=39;
    encrypted[pos] = '\0';

    return size; // We only read one character from the written string
}

// Define the functions that implement our file operations
static struct file_operations lkcamp_fops =
{
    .read = lkcamp_read,
    .write = lkcamp_write,
};

static int __init lkcamp_init(void)
{
    int ret;

    // Allocate a major and a minor number
    ret = alloc_chrdev_region(&lkcamp_dev, 0, 1, "lkcamp");
    if (ret)
        pr_err("Failed to allocate device number\n");

    // Initialize our character device structure
    cdev_init(&lkcamp_cdev, &lkcamp_fops);

    // Register our character device to our device number
    ret = cdev_add(&lkcamp_cdev, lkcamp_dev, 1);
    if (ret)
        pr_err("Char device registration failed\n");

    pr_info("LKCAMP driver initialized!\n");

    return 0;
}

static void __exit lkcamp_exit(void)
{
    // Clean up our mess
    cdev_del(&lkcamp_cdev);
    unregister_chrdev_region(lkcamp_dev, 1);

    pr_info("LKCAMP driver exiting!\n");
}

module_init(lkcamp_init); // Register our functions so they get called when our
module_exit(lkcamp_exit); // module is loaded and unloaded

MODULE_AUTHOR("LKCAMP");
MODULE_DESCRIPTION("Acelera's incredibly useful caeser driver");
MODULE_LICENSE("GPL");
