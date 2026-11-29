/*
 * Copyright (C) 2012 Avionic Design GmbH
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sub license,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice (including the
 * next paragraph) shall be included in all copies or substantial portions
 * of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT. IN NO EVENT SHALL
 * THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */


#include <linux/module.h>
#include <linux/init.h>
#include <linux/hdmi.h>
#include <linux/string.h>
#include <linux/errno.h>

/* Unmodified algorithm from drivers/video/hdmi.c, Linux 3.10.37 tree. */
int hdmi_avi_infoframe_init(struct hdmi_avi_infoframe *frame)
{
 memset(frame, 0, sizeof(*frame));
 frame->type = HDMI_INFOFRAME_TYPE_AVI;
 frame->version = 2;
 frame->length = 13;
 return 0;
}
EXPORT_SYMBOL(hdmi_avi_infoframe_init);

static int __init hdmi_compat_load(void)
{
 struct hdmi_avi_infoframe actual;
 struct hdmi_avi_infoframe expected;
 memset(&actual, 0xa5, sizeof(actual));
 memset(&expected, 0, sizeof(expected));
 expected.type = HDMI_INFOFRAME_TYPE_AVI;
 expected.version = 2;
 expected.length = 13;
 if (hdmi_avi_infoframe_init(&actual) || memcmp(&actual, &expected, sizeof(actual))) {
  pr_err("hdmi_compat: self-test FAILED\n");
  return -EINVAL;
 }
 pr_info("hdmi_compat: self-test PASS, AVI structure size=%u\n", (unsigned)sizeof(actual));
 return 0;
}
static void __exit hdmi_compat_unload(void) { }
module_init(hdmi_compat_load);
module_exit(hdmi_compat_unload);
MODULE_LICENSE("Dual MIT/GPL");
MODULE_DESCRIPTION("Linux 3.10 HDMI AVI initializer compatibility export");
MODULE_VERSION("0.1");
