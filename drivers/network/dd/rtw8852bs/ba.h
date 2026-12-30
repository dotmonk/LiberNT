/*
 * PROJECT:     LiberNT Realtek RTL8852BS Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Block Ack action frames and BA CAM H2C packing
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */
#ifndef _RTW8852BS_BA_H_
#define _RTW8852BS_BA_H_

#define RTW_ACTION_BLOCK_ACK            3
#define RTW_ADDBA_REQUEST               0
#define RTW_ADDBA_RESPONSE              1
#define RTW_DELBA                       2
#define RTW_ADDBA_STATUS_SUCCESS        0
#define RTW_ADDBA_STATUS_REFUSED        37
#define RTW_ADDBA_REQUEST_LENGTH        9
#define RTW_ADDBA_RESPONSE_LENGTH       9
#define RTW_DELBA_LENGTH                6
#define RTW_DELBA_INITIATOR             0x0800
#define RTW_BA_POLICY_IMMEDIATE         0x0002
#define RTW_BA_TID_SHIFT                2
#define RTW_BA_TID_MASK                 0x003C
#define RTW_BA_BUFSIZE_SHIFT            6
#define RTW_BA_BUFSIZE_MASK             0xFFC0
#define RTW_BA_BUFSIZE_DEFAULT          64
#define RTW_BA_CAM_ENTRIES              2
#define RTW_H2C_CL_BA_CAM               0x0C
#define RTW_H2C_FUNC_MAC_BA_CAM         0x00
#define RTW_H2C_BA_CAM_LENGTH           8
#define RTW_H2C_BA_CAM_W0_VALID         0x00000001UL
#define RTW_H2C_BA_CAM_W0_INIT_REQ      0x00000002UL
#define RTW_H2C_BA_CAM_W0_ENTRY_SHIFT   2
#define RTW_H2C_BA_CAM_W0_TID_SHIFT     4
#define RTW_H2C_BA_CAM_W0_MACID_SHIFT   8
#define RTW_H2C_BA_CAM_W0_BMAP_SHIFT    16
#define RTW_H2C_BA_CAM_W0_SSN_SHIFT     20

static __inline
USHORT
RtwBaParams(
    _In_ UCHAR Tid,
    _In_ USHORT BufSize)
{
    return (USHORT)(RTW_BA_POLICY_IMMEDIATE |
                    (((ULONG)Tid << RTW_BA_TID_SHIFT) & RTW_BA_TID_MASK) |
                    (((ULONG)BufSize << RTW_BA_BUFSIZE_SHIFT) & RTW_BA_BUFSIZE_MASK));
}

static __inline
UCHAR
RtwBaParamsTid(
    _In_ USHORT Params)
{
    return (UCHAR)((Params & RTW_BA_TID_MASK) >> RTW_BA_TID_SHIFT);
}

static __inline
USHORT
RtwBaParamsBufSize(
    _In_ USHORT Params)
{
    return (USHORT)((Params & RTW_BA_BUFSIZE_MASK) >> RTW_BA_BUFSIZE_SHIFT);
}

static __inline
USHORT
RtwBaStartingSequence(
    _In_ USHORT SeqCtrl)
{
    return (USHORT)(SeqCtrl >> 4);
}

static __inline
ULONG
RtwAppendAddbaResponse(
    _Out_writes_bytes_(RTW_ADDBA_RESPONSE_LENGTH) PUCHAR Out,
    _In_ UCHAR DialogToken,
    _In_ USHORT Status,
    _In_ USHORT Params,
    _In_ USHORT Timeout)
{
    Out[0] = RTW_ACTION_BLOCK_ACK;
    Out[1] = RTW_ADDBA_RESPONSE;
    Out[2] = DialogToken;
    Out[3] = (UCHAR)Status;
    Out[4] = (UCHAR)(Status >> 8);
    Out[5] = (UCHAR)Params;
    Out[6] = (UCHAR)(Params >> 8);
    Out[7] = (UCHAR)Timeout;
    Out[8] = (UCHAR)(Timeout >> 8);
    return RTW_ADDBA_RESPONSE_LENGTH;
}

static __inline
VOID
RtwPutBaCamH2c(
    _Out_writes_bytes_(RTW_H2C_BA_CAM_LENGTH) PUCHAR Out,
    _In_ BOOLEAN Valid,
    _In_ UCHAR EntryIdx,
    _In_ UCHAR MacId,
    _In_ UCHAR Tid,
    _In_ USHORT BufSize,
    _In_ USHORT Ssn)
{
    ULONG W0 = ((ULONG)MacId << RTW_H2C_BA_CAM_W0_MACID_SHIFT) |
               (((ULONG)EntryIdx << RTW_H2C_BA_CAM_W0_ENTRY_SHIFT) & 0x0C);

    if (Valid)
    {
        W0 |= RTW_H2C_BA_CAM_W0_VALID |
              RTW_H2C_BA_CAM_W0_INIT_REQ |
              (((ULONG)Tid << RTW_H2C_BA_CAM_W0_TID_SHIFT) & 0xF0) |
              ((ULONG)(BufSize > 64 ? 4 : 0) << RTW_H2C_BA_CAM_W0_BMAP_SHIFT) |
              (((ULONG)Ssn << RTW_H2C_BA_CAM_W0_SSN_SHIFT) & 0xFFF00000UL);
    }

    Out[0] = (UCHAR)W0;
    Out[1] = (UCHAR)(W0 >> 8);
    Out[2] = (UCHAR)(W0 >> 16);
    Out[3] = (UCHAR)(W0 >> 24);
    Out[4] = 0;
    Out[5] = 0;
    Out[6] = 0;
    Out[7] = 0;
}

#endif
