
/**
 *
 *
 * @author L. Rettore
 * @date 
 *
 */
#include <linux/version.h>
#include <linux/module.h>
#include <linux/init.h>
#include <linux/printk.h>
#include <linux/types.h>
#include <linux/cdev.h>
#include <linux/mutex.h>
#include <linux/string.h>
#include <linux/fs.h> // file_operations
int ads1115_major =   0; // use dynamic major
int ads1115_minor =   0;

#define NUM_DEV 1 //number of devices to add

MODULE_AUTHOR("Lucas Rettore"); 
MODULE_LICENSE("Dual BSD/GPL");

struct ads1115_dev {
     struct cdev cdev; 
     struct mutex lock;
     struct class *class;
     struct i2c_client *client;
     struct i2c_adapter *i2c_adapter
     int data;
     uint8_t *kernel_buffer;
 };

static struct ads1115_dev ads1115_device;

/* Function prototypes */

int ads1115_open(struct inode *inode, struct file *filp)
{
    PDEBUG("open");
    
    int minor = iminor(inode);
     if (minor >= NUM_DEV)
        return -ENODEV;

    struct ads1115_dev *dev; /* device information */

     
    dev = container_of(inode->i_cdev, struct ads1115_dev, cdev);
    if (!dev)
        return -ENODEV;
    filp->private_data = dev; /* for other methods */

   
    return 0; /* success */ 
}

int ads1115_release(struct inode *inode, struct file *filp)
{
    PDEBUG("release");
  
    return 0;
}

loff_t ads1115_llseek(struct file *filp, loff_t f_pos, int whence)
{
    struct ads1115_dev *dev; 
    dev = filp->private_data; 

    // Lock
    mutex_lock(&dev->lock);


    loff_t ret =  fixed_size_llseek(filp, f_pos, whence, dev->size);

    mutex_unlock(&dev->lock);
    return ret;
}

ssize_t ads1115_read(struct file *filp, char __user *buf, size_t count,
                loff_t *f_pos)
{
    PDEBUG("read %zu bytes with offset %lld",count,*f_pos);
    
   // Make vars
    ssize_t ret =0;

    struct ads1115_dev *dev; 
    dev = filp->private_data; 

      // Lock
    mutex_lock(&dev->lock);


    ret = I2C_Read(dev, dev->kernel_buffer, count);
    if (ret < 0)
    {
        printk(KERN_ERR "I2C Read failed\n");
        goto unlock;
    }


   

    //copy to user space
    if(copy_to_user(buf, dev->kernel_buffer, count)!=0)
    {
        printk(KERN_ERR "Failed to copy data to user space\n");
        ret = -EFAULT;
        goto unlock;
    }
           
      
   
   

    unlock:
    mutex_unlock(&dev->lock);
    return ret;
}

ssize_t ads1115_write(struct file *filp, const char __user *buf, size_t count,
                loff_t *f_pos)
{
    unsigned char buf[2] = {0};
    int ret;


    
   
   mutex_lock(&dev->lock);
 


    
    //allocate memory to temporary buffer to expand tmp_entry
    char *tempBuf = krealloc(dev->tmp_entry.buffptr, count+dev->tmp_entry.size, GFP_KERNEL);
    if (!tempBuf)
    {
        kfree(kbuf);
        mutex_unlock(&dev->lock);
        return -ENOMEM;
    }
    
    //tmp_entry points to the new allocated expanded memory
    dev->tmp_entry.buffptr = tempBuf;
    

  

  
    PDEBUG("write %zu bytes with offset %lld",count,*f_pos);
    mutex_unlock(&dev->lock);

    kfree(kbuf);
    retval=count;

    //to do yet
    return retval;
}

{
    struct aesd_dev *dev; /* device information */
    dev = filp->private_data; 


    if (mutex_lock_interruptible(&dev->lock)) 
    {
        return -ERESTARTSYS;
    }


    mutex_unlock(&dev->lock);

    return 0;

}

long ads1115_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
    struct aesd_dev *dev; /* device information */
    dev = filp->private_data; 
    long ret = -ENOTTY;

    switch (cmd) {
    case XXXXX:
    struct ads1115_seekto seekto;
        if (copy_from_user(&seekto, (const void __user *)arg, sizeof(seekto))!=0)
        {
            return -EFAULT;
        }
        else
        {
        
            printk(KERN_INFO "write cmd from user: %d\n", seekto.write_cmd);
            printk(KERN_INFO "write offset from user: %d\n", seekto.write_cmd_offset);
        }
       
        break;
    }


    return ret;

}

/** This function reads one byte of the data from the I2C client
**
**  Arguments:
**      out_buff -> buffer wherer the data to be copied
**      len      -> Length of the data to be read
** 
*/
static int I2C_Read(struct ads1115_dev *dev, unsigned char *out_buf, unsigned int len)
{
    /*
    ** Sending Start condition, Slave address with R/W bit, 
    ** ACK/NACK and Stop condtions will be handled internally.
    */ 


    int ret = i2c_master_recv(dev->client, out_buf, len);
    
    return ret;
}

static int I2C_Write(struct ads1115_dev *dev, unsigned char *buf, unsigned int len)
{


    /*
    ** Sending Start condition, Slave address with R/W bit, 
    ** ACK/NACK and Stop condtions will be handled internally.
    */ 
    int ret = i2c_master_send(dev->client, buf, len);
    
    return ret;
}

static int ADS1115_INIT(struct ads1115_dev *dev)
{
    unsigned char config[3] = {0};
    int ret =0;
    //Config register address
    config[0] = 0x01; 

    //Config register value
    config[1] = 0x02; //MSB Config: Multiplexer default, Continuous mode , FS=+/-4.096V, 
    config[2] = 0x00; //LSB 128SPS and rest default

    ret = I2C_Write(dev, config, 3);
    if (ret < 0)
    {
        printk(KERN_ERR "I2C Write failed during INIT\n");
        return ret;
    }

    //Point to Conversion Register  to start conversions/readings
    config[0] = 0x00; 
    ret = I2C_Write(dev, config, 1);
     if (ret < 0)
    {
        printk(KERN_ERR "I2C Write failed during INIT\n");
        return ret;
    }

    msleep(10); //wait for conversion to complete
    return 0;
}

/*** This function getting called when the slave has been found
** Note : This will be called only once when we load the driver.*/
static int ads1115_probe(struct i2c_client *client,
                         const struct i2c_device_id *id)
{
    struct ads1115_dev *dev;
    dev = &ads1115_device;
    int ret =0;


    unsigned char buf[2] = {0};

    mutex_init(&dev->lock);
    dev->client = client;
    dev->dev = NULL; /* will be set when device_create runs in setup_cdev */
    i2c_set_clientdata(client, dev);

    /* any ADS1115 hardware init (optional) */

    pr_info("ads1115: client registered at 0x%02x\n", client->addr); //i2c address

    ret = ADS1115_INIT(dev);
    return ret;
}

static const struct i2c_device_id ads1115_id[] = {
        { "ads1115", 0 },
        { }
};
MODULE_DEVICE_TABLE(i2c, ads1115_id);


struct file_operations ads1115_fops = {
    .owner =    THIS_MODULE,
    .read =     ads1115_read,
    .write =    ads1115_write,
    .open =     ads1115_open,
    .release =  ads1115_release,
    .llseek =   ads1115_llseek,
    .unlocked_ioctl = ads1115_ioctl
};

static struct i2c_driver ads1115_driver = {
        .driver = {
            .name   = DRIVER_NAME
        },
        .probe          = ads1115_probe,
        .remove         = ads1115_remove,
        .id_table       = ads1115_id,
};


static int ads1115_setup_cdev(struct ads1115_dev *dev)
{
    int err, devno = MKDEV(ads1115_major, ads1115_minor);

    cdev_init(&dev->cdev, &ads1115_fops);
    dev->cdev.owner = THIS_MODULE;
    err = cdev_add (&dev->cdev, devno, 1);
    if (err) 
    {
        printk(KERN_ERR "Error %d adding ADS1115 cdev", err);
        return err;
    }

    /* Creating struct class */
    #if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
        // For Kernel 6.4.0 and newer (uses only one argument)
        dev->class = class_create("ads1115_class");
        if (IS_ERR(dev->class)) 
        {
            printk(KERN_ERR "Cannot create class\n");
            cdev_del(&dev->cdev);
            return PTR_ERR( dev->class);
        }
    #else
        // For older kernels (uses two arguments)
        dev->class = class_create(THIS_MODULE, "ads1115_class");
        if (IS_ERR( dev->class)) 
        {
        printk(KERN_ERR "Cannot create class\n");
        cdev_del(&dev->cdev);
        return PTR_ERR( dev->class);
        }
    #endif

    //Creating device - not using mknod
    struct device *dev_ret;
    dev_ret = device_create(dev->class, NULL, devno, NULL, "ads1115char");
    if (IS_ERR(dev_ret)) {
        printk(KERN_ERR "Cannot create device\n");
        class_destroy(dev->class);
        cdev_del(&dev->cdev);
        return PTR_ERR(dev_ret);
    }

    
    return 0;
}


static int __init ads1115_init_module(void)
{
    dev_t dev = 0;
    int result;

    result = alloc_chrdev_region(&dev, ads1115_minor, NUM_DEV, "ads1115char");

    

    if (result < 0) {
        printk(KERN_WARNING "Can't get major\n");
        return result;
    }

   
    ads1115_major = MAJOR(dev);
    ads1115_minor = MINOR(dev); 

    //specific initialization
    mutex_init(&ads1115_device.lock);


    result = ads1115_setup_cdev(&ads1115_device);

    if( result < 0 ) {
        unregister_chrdev_region(dev, 1);
        return result;
    }

     //Register the I2C driver manually
    result = i2c_add_driver(&ads1115_driver);
    if (result < 0) {
        dev_t devno = MKDEV(ads1115_major, ads1115_minor);
        device_destroy(ads1115_device.class, devno);
        class_destroy(ads1115_device.class);
        cdev_del(&ads1115_device.cdev);
        unregister_chrdev_region(dev, 1);
        return result;
    }



    printk(KERN_INFO "Device and i2c Driver Insert Done\n");
    return 0;

}

static void __exit ads1115_cleanup_module(void)
{
    //Must be FIRST
    i2c_del_driver(&ads1115_driver);

    dev_t devno = MKDEV(ads1115_major, ads1115_minor);
    

    if (ads1115_device.class)
    {
        device_destroy(ads1115_device.class, devno);
        class_destroy(ads1115_device.class);
    }
       

    if (ads1115_device.cdev.ops)
        cdev_del(&ads1115_device.cdev);

    mutex_destroy(&ads1115_device.lock);

    unregister_chrdev_region(devno, 1);

    printk(KERN_INFO "ads1115: module unloaded\n");
}



module_init(ads1115_init_module);
module_exit(ads1115_cleanup_module);
