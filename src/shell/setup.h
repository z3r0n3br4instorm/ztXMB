/* Initial Setup: puts the system of the live medium on a drive, page by page. */
#ifndef ZRN_XMB_SETUP_H
#define ZRN_XMB_SETUP_H
#include <stdbool.h>

void setup_init(void);      /* opens it after the start-up if the medium was started for that */
bool setup_possible(void);  /* this is the live medium */
void setup_start(void);
bool setup_running(void);   /* the menu is not shown then */
int setup_zone_count(void);
const char *setup_zone_id(int i);
const char *setup_zone_label(int i);
#endif
