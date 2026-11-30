/*
 * This software is contributed or developed by KYOCERA Corporation.
 * (C) 2014 KYOCERA Corporation
 * (C) 2016 KYOCERA Corporation
 * (C) 2018 KYOCERA Corporation
 * (C) 2021 KYOCERA Corporation
 */
/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/miscdevice.h>
#include <linux/poll.h>
#include "sensor_micon_driver.h"
#include "sensor_com.h"

#define KCFREEFALL_DETECT     (0x0001)
#define ABS_X_DUMMY_VAL            (-1)

static atomic_t kc_freefall_interrupt_kind;
static atomic_t kc_freefall_interrupt_flag;

static ssize_t kc_freefall_sensor_enable_show(struct device *dev,
    struct device_attribute *attr,
    char *buf);
static ssize_t kc_freefall_sensor_enable_store(struct device *dev,
    struct device_attribute *attr,
    const char *buf,
    size_t count);
static ssize_t kc_freefall_sensor_data_show(struct device *dev,
    struct device_attribute *attr,
    char *buf);
static ssize_t kc_freefall_sensor_interrupt_kind_show(struct device *dev,
    struct device_attribute *attr,
    char *buf);

static int32_t kc_freefall_sensor_get_data( enum sensor_e_type type, union sensor_freefall_read_data_u *read_data );
static int32_t kc_freefall_sensor_open( struct inode* inode, struct file* filp );
static int32_t kc_freefall_sensor_release( struct inode* inode, struct file* filp );
static unsigned int kc_freefall_sensor_poll(struct file *fp, poll_table *wait);
static void kc_freefall_sensor_set_input_params( struct input_dev *dev );

static DEVICE_ATTR( enable,
    S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP,
    kc_freefall_sensor_enable_show,
    kc_freefall_sensor_enable_store
);
static DEVICE_ATTR( data,
    S_IRUSR|S_IRGRP,
    kc_freefall_sensor_data_show,
    NULL
);
static DEVICE_ATTR( interrupt_kind,
    S_IRUSR|S_IRGRP,
    kc_freefall_sensor_interrupt_kind_show,
    NULL
);

static struct attribute *kc_freefall_sensor_attributes[] = {
    &dev_attr_enable.attr,
    &dev_attr_data.attr,
    &dev_attr_interrupt_kind.attr,
    NULL
};

static struct attribute_group kc_freefall_sensor_attr_grp = {
    .attrs = kc_freefall_sensor_attributes
};

struct sensor_input_info_str kc_freefall_sensor_input_info =
{
    NULL,
    kc_freefall_sensor_set_input_params,
    &kc_freefall_sensor_attr_grp,
};

static struct file_operations kc_freefall_sensor_fops = {
  .owner   = THIS_MODULE,
  .open    = kc_freefall_sensor_open,
  .release = kc_freefall_sensor_release,
  .poll    = kc_freefall_sensor_poll,
};
static struct miscdevice kc_freefall_sensor_device = {
  .minor = MISC_DYNAMIC_MINOR,
  .name  = "kc_freefall_sensor_io",
  .fops  = &kc_freefall_sensor_fops,
};

static wait_queue_head_t kc_freefall_sensor_p_queue;

static ssize_t kc_freefall_sensor_enable_show(struct device *dev,
    struct device_attribute *attr,
    char *buf)
{
    ssize_t ret = 0;
    int enable = 0;

    if( SENSOR_ON == sensor_get_status(SENSOR_KC_FREEFALL_DETECT)) {
        enable |= KCFREEFALL_DETECT;
    }
    ret = sprintf(buf, "%x\n",enable);
    SENSOR_N_LOG("enable = %x",enable);

    return ret;
}

static ssize_t kc_freefall_sensor_enable_store(struct device *dev,
    struct device_attribute *attr,
    const char *buf,
    size_t count)
{
    int32_t enable = 0;

    sscanf(buf, "%x", &enable);
    SENSOR_N_LOG("enable[%d]",(int)enable);

    sensor_enable_with_suspend( SENSOR_KC_FREEFALL_DETECT, NULL, (bool)enable );
    return count;
}

static ssize_t kc_freefall_sensor_data_show(struct device *dev,
    struct device_attribute *attr,
    char *buf)
{
    int get_ret = 0;
    ssize_t ret = 0;
    union sensor_freefall_read_data_u read_data;

    memset(&read_data, 0, sizeof(read_data));

    get_ret = kc_freefall_sensor_get_data( SENSOR_KC_FREEFALL_DETECT, &read_data );
    if (  0 == get_ret ) {
        ret = sprintf( buf, "%d %d %d\n",
                       read_data.freefall_data.status, read_data.freefall_data.freefall_time, read_data.freefall_data.impact_value );
    }

    return ret;
}

static ssize_t kc_freefall_sensor_interrupt_kind_show(struct device *dev,
    struct device_attribute *attr,
    char *buf)
{
    ssize_t ret = 0;


    ret = sprintf( buf, "%x\n",
                   atomic_read(&kc_freefall_interrupt_kind) );
    SENSOR_N_LOG("interrupt kind = %x",atomic_read(&kc_freefall_interrupt_kind));
    atomic_set(&kc_freefall_interrupt_kind, 0);

    return ret;
}

static int32_t kc_freefall_sensor_get_data( enum sensor_e_type type, union sensor_freefall_read_data_u *read_data )
{
    int32_t ret = 0;
    struct kc_freefall_detect_data stFreefall;

    SENSOR_N_LOG("start type = %d",type);

    switch(type) {
        case SENSOR_KC_FREEFALL_DETECT:
            sensor_com_mutex_lock();
            sns_get_kc_freefall_detect_data(&stFreefall);
            sensor_com_mutex_unlock();
            read_data->freefall_data.status = stFreefall.status;
            read_data->freefall_data.freefall_time = stFreefall.freefall_time;
            read_data->freefall_data.impact_value = stFreefall.impact_value;
            break;
        default:
            SENSOR_ERR_LOG("invalid type:%d",type);
            break;
    }

    SENSOR_N_LOG("end");

    return ret;
}


static int32_t kc_freefall_sensor_open( struct inode* inode, struct file* filp )
{
    SENSOR_N_LOG("start");
    SENSOR_N_LOG("end");
    return 0;
}

static int32_t kc_freefall_sensor_release( struct inode* inode, struct file* filp )
{
    SENSOR_N_LOG("start");
    SENSOR_N_LOG("end");
    return 0;
}

static unsigned int kc_freefall_sensor_poll(struct file *fp, poll_table *wait)
{
    unsigned int ret = 0;
    unsigned int int_flag = 0;

    poll_wait(fp, &kc_freefall_sensor_p_queue, wait);
    int_flag = atomic_read(&kc_freefall_interrupt_flag);
    if( int_flag ) {
        ret = POLLIN | POLLPRI;
        atomic_set(&kc_freefall_interrupt_flag,0);
    }

    return ret;
}

static void kc_freefall_sensor_set_input_params( struct input_dev *dev )
{
    if(!dev){
        SENSOR_ERR_LOG("bad parm --> dev is NULL");
        return;
    }

    dev->name = "kc_freefall_sensor";
    dev->id.bustype = BUS_SPI;
    set_bit(KEY_WAKEUP, dev->evbit);
    input_set_capability(dev, EV_KEY, KEY_WAKEUP);
    input_set_capability(dev, EV_ABS, ABS_X);
    input_set_abs_params(dev, ABS_X, INT_MIN, INT_MAX, 0, 0);

    return;
}

void kc_freefall_sensor_detect_interrupt( void )
{
    uint32_t tmp_kind = 0;

    if ( SENSOR_ON == sensor_get_status(SENSOR_KC_FREEFALL_DETECT) ) {
        tmp_kind = atomic_read(&kc_freefall_interrupt_kind);
        tmp_kind |= KCFREEFALL_DETECT;
        atomic_set(&kc_freefall_interrupt_kind,tmp_kind);
        atomic_set(&kc_freefall_interrupt_flag,1);
        wake_up_interruptible(&kc_freefall_sensor_p_queue);

        sensor_report_abs_current_time(kc_freefall_sensor_input_info.dev);
        input_report_abs( kc_freefall_sensor_input_info.dev, ABS_X, ABS_X_DUMMY_VAL );
        input_report_abs( kc_freefall_sensor_input_info.dev, ABS_X, 1 );
        input_sync( kc_freefall_sensor_input_info.dev );
    }
    return;
}

void kc_freefall_sensor_driver_init(void)
{
    int32_t ret;

    atomic_set(&kc_freefall_interrupt_kind,0);
    atomic_set(&kc_freefall_interrupt_flag,0);

    ret = sensor_input_init( &kc_freefall_sensor_input_info );
    SENSOR_N_LOG("sensor_input_init()-->ret[%d] dev[%p]",
                  ret, kc_freefall_sensor_input_info.dev );

    if( (0 != ret) || (NULL == (kc_freefall_sensor_input_info.dev))) {
        SENSOR_ERR_LOG("fail sensor_input_init()");
        return;
    }

    ret = misc_register(&kc_freefall_sensor_device);
    if (ret) {
        SENSOR_ERR_LOG("fail misc_register()-->ret[%d]",(int)ret);
        return;
    }

    init_waitqueue_head(&kc_freefall_sensor_p_queue);

    return;
}

EXPORT_SYMBOL(kc_freefall_sensor_driver_init);
