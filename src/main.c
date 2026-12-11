/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"

static const cube_host_v1 *host;
enum { ACTION = 1 };
static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi != CUBE_ABI_V1 || api->size < sizeof(cube_host_v1) || !api->redraw) return -71;
  host=api; return 0;
}
static int32_t deactivate(void) { host=NULL; return 0; }
static const char *title(uint32_t page) { (void)page; return "系统关于"; }
static int32_t render(uint32_t page, const cube_ui_v1 *ui) {
  if (!host || page || !ui || ui->abi != CUBE_ABI_V1 || ui->size < sizeof(*ui) || !ui->row) return -22;
  ui->row(ui->parent, "系统关于", NULL, 0, CUBE_ROW_HEADING);
  ui->row(ui->parent, "当前状态", "待 Core 能力接入", 0, CUBE_ROW_INFO);
  ui->row(ui->parent, "关于信息编辑接口待 Core 提供", NULL, 0, CUBE_ROW_INFO | CUBE_ROW_WRAP);
  return 0;
}
static int32_t event(uint32_t page, uint32_t action) { (void)page; (void)action; return -95; }
const cube_plugin_v1 cube_plugin={ .size=sizeof(cube_plugin_v1), .magic=CUBE_DESCRIPTOR_MAGIC, .abi=CUBE_ABI_V1, .id="system_about", .page_count=1, .activate=activate, .deactivate=deactivate, .title=title, .render=render, .event=event };
