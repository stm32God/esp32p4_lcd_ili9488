#ifndef __UPLOAD_H_
#define	__UPLOAD_H_
#include "shared.h"

void upload_task(void *arg);

extern void relay_send_ack(uint8_t state, bool trigger);
extern void lcd_send_ack(bool lcd_switch);
void init_upload(void);
#endif  