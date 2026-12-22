#ifndef DS45_TEST_CELL_PAD_H
#define DS45_TEST_CELL_PAD_H

#include <stdint.h>

#define CELL_PAD_MAX_CODES 64
#define CELL_PAD_MAX_PORT_NUM 7
#define CELL_PAD_OK 0
#define CELL_PAD_ERROR_UNINITIALIZED -1
#define CELL_PAD_STATUS_LDD_CONNECTED 5

typedef struct {
	int32_t len;
	uint32_t button[CELL_PAD_MAX_CODES];
} CellPadData;

typedef struct {
	uint32_t max_connect;
	uint32_t now_connect;
	uint32_t system_info;
	uint32_t port_status[CELL_PAD_MAX_PORT_NUM];
	uint32_t port_setting[CELL_PAD_MAX_PORT_NUM];
	uint32_t device_capability[CELL_PAD_MAX_PORT_NUM];
	uint32_t device_type[CELL_PAD_MAX_PORT_NUM];
} CellPadInfo2;

typedef struct {
	uint32_t max_connect;
	uint32_t now_connect;
	uint32_t info;
	uint32_t status[CELL_PAD_MAX_PORT_NUM];
	uint32_t vendor_id[CELL_PAD_MAX_PORT_NUM];
	uint32_t product_id[CELL_PAD_MAX_PORT_NUM];
} CellPadInfo;

int32_t cellPadGetInfo2(CellPadInfo2 *info);
int32_t cellPadGetInfo(CellPadInfo *info);
int32_t cellPadSetPortSetting(uint32_t port_no, uint32_t setting);
int32_t cellPadLddDataInsert(int32_t handle, const CellPadData *data);

#endif
