/* This software is contributed or developed by KYOCERA Corporation.
 * (C) 2019 KYOCERA Corporation
 * (C) 2022 KYOCERA Corporation
 */
#ifndef _SENSORTEK_STK3338_I2C_FUNC_H_
#define _SENSORTEK_STK3338_I2C_FUNC_H_

#ifdef CONFIG_USE_MICON_SOFT_STRUCTURE
int ps_als_init_stk3338(void);
void ps_als_exit_stk3338(void);
bool als_sensor_get_en_first_stk3338(void);
ssize_t als_val_show_stk3338(char *buf);
ssize_t ps_val_show_stk3338(char *buf);
ssize_t als_status_show_stk3338(char *buf);
ssize_t ps_status_show_stk3338(char *buf);
ssize_t als_d0d1_show_stk3338(char *buf);
ssize_t als_imit_show_stk3338(char *buf);
ssize_t als_imit_store_stk3338(const char *buf);
ssize_t als_properties_store_stk3338(const char *buf);
ssize_t als_properties_show_stk3338(char *buf);
ssize_t ps_properties_store_stk3338(const char *buf);
ssize_t ps_properties_show_stk3338(char *buf);
ssize_t ps_valid_show_stk3338(char *buf);
ssize_t ps_valid_store_stk3338(unsigned int valid);
ssize_t als_flush_store_stk3338(unsigned int flush);
ssize_t ps_flush_store_stk3338(unsigned int flush);
int32_t als_get_initialize_state_stk3338(void);
int32_t ps_get_initialize_state_stk3338(void);
#endif /*CONFIG_USE_MICON_SOFT_STRUCTURE*/
int32_t ps_sensor_activate_stk3338(bool enable);
int32_t als_sensor_activate_stk3338(bool enable);
uint32_t ps_sensor_get_count_stk3338(void);
void ps_calib_start_stk3338(void);
void ps_get_threshold_stk3338(uint16_t* th_detect, uint16_t* th_no_detect, uint16_t* distance_th);
bool ps_get_thresh_adj_stk3338(void);
bool probe_completed_stk3338(void);

#endif /* _SENSORTEK_STK3338_I2C_FUNC_H_ */