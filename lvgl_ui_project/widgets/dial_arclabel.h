#ifndef DIAL_ARCLABEL_H
#define DIAL_ARCLABEL_H

#include "dial_arclabel_gen.h"
#include "lvgl/lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Register the custom XML parser during the application's existing widget
 * registration startup, before creating screens/components that use it. */
void dial_arclabel_register(void);

/* Custom widget API setters are declared in dial_arclabel_gen.h. */

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* DIAL_ARCLABEL_H */
