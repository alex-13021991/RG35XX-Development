#ifndef RG_DEVICE_H
#define RG_DEVICE_H
#ifdef __cplusplus
extern "C" {
#endif
/* Native RG35XX controls: volume 0..40, motor strength 0..100.
 * Return -1 on error with errno. Rumble duration is managed by SDL or caller. */
int rg_volume_get(void);
int rg_volume_set(int value);
int rg_motor_set(int strength);
#ifdef __cplusplus
}
#endif
#endif
