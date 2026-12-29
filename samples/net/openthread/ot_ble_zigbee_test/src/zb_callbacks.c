/*
 * Copyright (c) 2025-2026 Telink
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Zephyr entry point for the Telink Zigbee SDK sampleLight application.
 */
#include "zb_light.h"

static ev_timer_event_t *rejoinBackoffTimerEvt;
static ev_timer_event_t *steerTimerEvt;

static s32 sampleLight_bdbNetworkSteerStart(void *arg)
{
	if (zb_isDeviceFactoryNew()) {
		bdb_networkSteerStart();
	}

	steerTimerEvt = NULL;
	return -1;
}

static void classicJoinStart(void)
{
	printf("classic Join start\n");

	u16 jitter = 0;

	do {
		jitter = zb_random() % 0x0fff;
	} while (jitter == 0);

	if (!steerTimerEvt) {
		steerTimerEvt =
			TL_ZB_TIMER_SCHEDULE(sampleLight_bdbNetworkSteerStart, NULL, jitter);
	}
}

static s32 rejoinBackoff(void *arg)
{
	static bool rejoinMode = REJOIN_SECURITY;

	if (zb_isDeviceFactoryNew() || zb_isDeviceJoinedNwk()) {
		rejoinBackoffTimerEvt = NULL;
		return -1;
	}

	printf("rejoin mode = %d\n", rejoinMode);

	zb_rejoinSecModeSet(rejoinMode);
	zb_rejoinReq(zb_apsChannelMaskGet(), g_bdbAttrs.scanDuration);

	if (!ss_securityModeIsDistributed()) {
		rejoinMode = !rejoinMode;
	}

	return 0;
}

static void rejoinTimerStart(void)
{
	printf("rejoin timer start\n");

	if (!rejoinBackoffTimerEvt) {
		rejoinBackoffTimerEvt = TL_ZB_TIMER_SCHEDULE(rejoinBackoff, NULL, 60 * 1000);
	}
}

void bdbInitCb(u8 status, u8 joinedNetwork)
{
	printf("%s: status = %x, joined = %x\n", __func__, status, joinedNetwork);

	if (status == BDB_INIT_STATUS_SUCCESS) {
		if (joinedNetwork) {

		} else {
			classicJoinStart();
		}
	} else {
	}
}

void bdbCommissioningCb(u8 status, void *arg)
{
	printf("bdbCommCb: status = %x\n", status);

	switch (status) {
	case BDB_COMMISSION_STA_SUCCESS:
		break;
	case BDB_COMMISSION_STA_IN_PROGRESS:
		break;
	case BDB_COMMISSION_STA_NOT_AA_CAPABLE:
		break;
	case BDB_COMMISSION_STA_NO_NETWORK:
	case BDB_COMMISSION_STA_TCLK_EX_FAILURE:
	case BDB_COMMISSION_STA_TARGET_FAILURE:
		classicJoinStart();
		break;
	case BDB_COMMISSION_STA_FORMATION_FAILURE:
		break;
	case BDB_COMMISSION_STA_NO_IDENTIFY_QUERY_RESPONSE:
		break;
	case BDB_COMMISSION_STA_BINDING_TABLE_FULL:
		break;
	case BDB_COMMISSION_STA_NO_SCAN_RESPONSE:
		break;
	case BDB_COMMISSION_STA_NOT_PERMITTED:
		break;
	case BDB_COMMISSION_STA_REJOIN_FAILURE:
	case BDB_LOSS_CONNECTIVITY:
		rejoinTimerStart();
		break;
	case BDB_COMMISSION_STA_FORMATION_DONE:
		break;
	default:
		break;
	}
}

void bdbIdentifyCb(u8 endpoint, u16 srcAddr, u16 identifyTime)
{
	printf("%s\n", __func__);
}

void leaveIndHandler(nlme_leave_ind_t *pLeaveInd)
{
	printf("leave_ind:\n");
}

void leaveCnfHandler(nlme_leave_cnf_t *pLeaveCnf)
{
	printf("leave_cnf:\n");
}

bool panidConflictIndicateHandler(u16 newPanId)
{
	return false;
}

void nwkStatusIndHandler(zdo_nwk_status_ind_t *pNwkStatusInd)
{

	if (pNwkStatusInd->status == NWK_COMMAND_STATUS_BAD_FRAME_COUNTER) {
		tl_zb_normal_neighbor_entry_t *nbe =
			nwk_neTblGetByShortAddr(pNwkStatusInd->shortAddr);
		if (nbe) {
			if ((nbe->frameCounterFailCnt >= 10) &&
			    (nbe->receivedFrameCnt < nbe->incomingFrameCnt)) {
				nbe->incomingFrameCnt = 0;
			}
		}
	} else if (pNwkStatusInd->status == NWK_COMMAND_STATUS_BAD_KEY_SEQUENCE_NUMBER) {
	}
}

static void zclReadRspCmd(zclIncoming_t *pInMsg)
{
	zclReadRspCmd_t *pReadRspCmd = (zclReadRspCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pReadRspCmd;
	(void)clusterId;
}

static void zclWriteReqCmd(zclIncoming_t *pInMsg)
{
	zclWriteCmd_t *pWriteReqCmd = (zclWriteCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;
	u8 numAttr = pWriteReqCmd->numAttr;
	zclWriteRec_t *attr = pWriteReqCmd->attrList;

	printf("%s: clusterId = %x, numAttr = %d\n", __func__, clusterId, numAttr);
}

static void zclWriteRspCmd(zclIncoming_t *pInMsg)
{
	zclWriteRspCmd_t *pWriteRspCmd = (zclWriteRspCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pWriteRspCmd;
	(void)clusterId;
}

static void zclCfgReportCmd(zclIncoming_t *pInMsg)
{
	zclCfgReportCmd_t *pCfgReportCmd = (zclCfgReportCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pCfgReportCmd;
	(void)clusterId;
}

static void zclCfgReportRspCmd(zclIncoming_t *pInMsg)
{
	zclCfgReportRspCmd_t *pCfgReportRspCmd = (zclCfgReportRspCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pCfgReportRspCmd;
	(void)clusterId;
}

static void zclReportCmd(zclIncoming_t *pInMsg)
{
	zclReportCmd_t *pReportCmd = (zclReportCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pReportCmd;
	(void)clusterId;
}

static void zclDfltRspCmd(zclIncoming_t *pInMsg)
{
	zclDefaultRspCmd_t *pDftRspCmd = (zclDefaultRspCmd_t *)pInMsg->attrCmd;
	apsdeDataInd_t *pApsdeInd = (apsdeDataInd_t *)pInMsg->msg;
	u16 clusterId = pApsdeInd->indInfo.cluster_id;

	printf("%s: clusterId = %x\n", __func__, clusterId);
	(void)pDftRspCmd;
	(void)clusterId;
}

void zclFoundationMsgHandler(zclIncoming_t *pInHdlrMsg)
{
	printf("%s: cmd = %x\n", __func__, pInHdlrMsg->hdr.cmd);

	switch (pInHdlrMsg->hdr.cmd) {
	case ZCL_CMD_READ_RSP:
		zclReadRspCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_WRITE:
	case ZCL_CMD_WRITE_NO_RSP:
		zclWriteReqCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_WRITE_RSP:
		zclWriteRspCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_CONFIG_REPORT:
		zclCfgReportCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_CONFIG_REPORT_RSP:
		zclCfgReportRspCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_REPORT:
		zclReportCmd(pInHdlrMsg);
		break;
	case ZCL_CMD_DEFAULT_RSP:
		zclDfltRspCmd(pInHdlrMsg);
		break;
	default:
		break;
	}
}

status_t zb_light_basic_cb(zclIncomingAddrInfo_t *pAddrInfo, u8 cmdId, void *cmdPayload)
{
	printf("%s: cmdId = %x\n", __func__, cmdId);

	return ZCL_STA_UNSUP_CLUSTER_COMMAND;
}
