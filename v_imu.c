#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/hrtimer.h>
#include <linux/ktime.h>
#include <linux/wait.h>
#include <linux/mutex.h>
#include <linux/ioctl.h>

#define DEVICE_NAME "v_imu0"
#define CLASS_NAME  "vimu"

#define VIMU_IOC_MAGIC  'V'
#define VIMU_IOC_RESET  _IO(VIMU_IOC_MAGIC, 0)
#define VIMU_IOC_RATE   _IOW(VIMU_IOC_MAGIC, 1, uint32_t)

struct imu_packet {
    uint32_t seq;
    int32_t  accel_x_mg;
    int32_t  accel_y_mg;
    int32_t  accel_z_mg;
    int32_t  temp_c_x100;
};

static dev_t dev_num;
static struct cdev vimu_cdev;
static struct class *vimu_class;

static struct hrtimer imu_timer;
static ktime_t timer_period;
static uint32_t sample_rate_ms = 100;

static struct imu_packet latest_pkt;
static bool data_ready = false;
static DECLARE_WAIT_QUEUE_HEAD(imu_wq);
static DEFINE_MUTEX(imu_lock);

static enum hrtimer_restart imu_timer_cb(struct hrtimer *timer)
{
    static uint32_t seq_cnt = 0;

    seq_cnt++;
    latest_pkt.seq         = seq_cnt;
    latest_pkt.accel_x_mg  = (int32_t)((seq_cnt * 17) % 200) - 100;
    latest_pkt.accel_y_mg  = (int32_t)((seq_cnt * 31) % 200) - 100;
    latest_pkt.accel_z_mg  = 1000 + (int32_t)((seq_cnt * 7) % 40) - 20;
    latest_pkt.temp_c_x100 = 3250 + (int32_t)(seq_cnt % 150);

    data_ready = true;
    wake_up_interruptible(&imu_wq);

    hrtimer_forward_now(timer, timer_period);
    return HRTIMER_RESTART;
}

static ssize_t vimu_read(struct file *filep, char __user *buf, size_t len, loff_t *offset)
{
    struct imu_packet pkt_copy;

    if (len < sizeof(struct imu_packet))
        return -EINVAL;

    if (wait_event_interruptible(imu_wq, data_ready))
        return -ERESTARTSYS;

    mutex_lock(&imu_lock);
    pkt_copy = latest_pkt;
    data_ready = false;
    mutex_unlock(&imu_lock);

    if (copy_to_user(buf, &pkt_copy, sizeof(pkt_copy)))
        return -EFAULT;

    return sizeof(pkt_copy);
}

static long vimu_ioctl(struct file *filep, unsigned int cmd, unsigned long arg)
{
    uint32_t new_rate;

    switch (cmd) {
    case VIMU_IOC_RESET:
        mutex_lock(&imu_lock);
        latest_pkt.seq = 0;
        mutex_unlock(&imu_lock);
        pr_info("v_imu: Sequence counter reset via IOCTL\n");
        break;

    case VIMU_IOC_RATE:
        if (copy_from_user(&new_rate, (uint32_t __user *)arg, sizeof(new_rate)))
            return -EFAULT;
        if (new_rate < 10 || new_rate > 5000)
            return -EINVAL;
        sample_rate_ms = new_rate;
        timer_period = ms_to_ktime(sample_rate_ms);
        pr_info("v_imu: Sampling period updated to %u ms\n", sample_rate_ms);
        break;

    default:
        return -ENOTTY;
    }
    return 0;
}

static const struct file_operations fops = {
    .owner          = THIS_MODULE,
    .read           = vimu_read,
    .unlocked_ioctl = vimu_ioctl,
};

static int __init vimu_init(void)
{
    if (alloc_chrdev_region(&dev_num, 0, 1, DEVICE_NAME) < 0)
        return -1;

    cdev_init(&vimu_cdev, &fops);
    if (cdev_add(&vimu_cdev, dev_num, 1) < 0)
        goto err_chrdev;

    vimu_class = class_create(THIS_MODULE, CLASS_NAME);
    if (IS_ERR(vimu_class))
        goto err_cdev;

    if (IS_ERR(device_create(vimu_class, NULL, dev_num, NULL, DEVICE_NAME)))
        goto err_class;

    timer_period = ms_to_ktime(sample_rate_ms);
    hrtimer_init(&imu_timer, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    imu_timer.function = &imu_timer_cb;
    hrtimer_start(&imu_timer, timer_period, HRTIMER_MODE_REL);

    pr_info("v_imu: Registered /dev/%s (Major:%d Minor:%d)\n",
            DEVICE_NAME, MAJOR(dev_num), MINOR(dev_num));
    return 0;

err_class:
    class_destroy(vimu_class);
err_cdev:
    cdev_del(&vimu_cdev);
err_chrdev:
    unregister_chrdev_region(dev_num, 1);
    return -1;
}

static void __exit vimu_exit(void)
{
    hrtimer_cancel(&imu_timer);
    device_destroy(vimu_class, dev_num);
    class_destroy(vimu_class);
    cdev_del(&vimu_cdev);
    unregister_chrdev_region(dev_num, 1);
    pr_info("v_imu: Module unloaded cleanly\n");
}

module_init(vimu_init);
module_exit(vimu_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Subhojit Bebarta");
MODULE_DESCRIPTION("Virtual IMU Character Device Driver with hrtimer & wait_queue");
