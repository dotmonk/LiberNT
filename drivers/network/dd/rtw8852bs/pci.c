/*
 * PROJECT:     LiberNT Realtek RTL8852BE Native 802.11 Miniport
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     PCIe transport and register access
 * COPYRIGHT:   Copyright 2026 Magnus Weinberg <magnus.weinberg@gmail.com>
 */

#include "rtw8852bs.h"
#include "pcibd.h"

#define NDEBUG
#include <debug.h>

#define RTW_PCI_CH12_RING                6
#define RTW_PCI_TX_POLL_US               100000
#define RTW_PCI_LBC_TIMER_2MS            8
#define RTW_PCI_TX_BURST_2048B           7
#define RTW_PCI_RX_BURST_128B            3
#define RTW_PCI_TAG_NUM_8                7
#define RTW_PCI_WD_DMA_INTVL_256NS       1

typedef struct _RTW_PCI_TX_CHANNEL
{
    UCHAR Dma;
    USHORT Num;
    USHORT Idx;
    USHORT Bdram;
    USHORT Desa;
    UCHAR BdramStart;
    UCHAR BdramMax;
    UCHAR BdramMin;
} RTW_PCI_TX_CHANNEL;

typedef struct _RTW_PCI_RX_CHANNEL
{
    USHORT Num;
    USHORT Idx;
    USHORT Desa;
} RTW_PCI_RX_CHANNEL;

static const RTW_PCI_TX_CHANNEL RtwPciTxChannels[RTW_PCI_TX_RINGS] =
{
    { 0, R_AX_ACH0_TXBD_NUM, R_AX_ACH0_TXBD_IDX, R_AX_ACH0_BDRAM_CTRL, R_AX_ACH0_TXBD_DESA_L, 0, 5, 2 },
    { 1, R_AX_ACH1_TXBD_NUM, R_AX_ACH1_TXBD_IDX, R_AX_ACH1_BDRAM_CTRL, R_AX_ACH1_TXBD_DESA_L, 5, 5, 2 },
    { 2, R_AX_ACH2_TXBD_NUM, R_AX_ACH2_TXBD_IDX, R_AX_ACH2_BDRAM_CTRL, R_AX_ACH2_TXBD_DESA_L, 10, 5, 2 },
    { 3, R_AX_ACH3_TXBD_NUM, R_AX_ACH3_TXBD_IDX, R_AX_ACH3_BDRAM_CTRL, R_AX_ACH3_TXBD_DESA_L, 15, 5, 2 },
    { 8, R_AX_CH8_TXBD_NUM, R_AX_CH8_TXBD_IDX, R_AX_CH8_BDRAM_CTRL, R_AX_CH8_TXBD_DESA_L, 20, 4, 1 },
    { 9, R_AX_CH9_TXBD_NUM, R_AX_CH9_TXBD_IDX, R_AX_CH9_BDRAM_CTRL, R_AX_CH9_TXBD_DESA_L, 24, 4, 1 },
    { RTW_DMA_CH_H2C, R_AX_CH12_TXBD_NUM, R_AX_CH12_TXBD_IDX, R_AX_CH12_BDRAM_CTRL, R_AX_CH12_TXBD_DESA_L, 28, 4, 1 },
};

static const RTW_PCI_RX_CHANNEL RtwPciRxChannels[RTW_PCI_RX_RINGS] =
{
    { R_AX_RXQ_RXBD_NUM, R_AX_RXQ_RXBD_IDX, R_AX_RXQ_RXBD_DESA_L },
    { R_AX_RPQ_RXBD_NUM, R_AX_RPQ_RXBD_IDX, R_AX_RPQ_RXBD_DESA_L },
};

static
BOOLEAN
RtwPciValid(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Size)
{
    if (Adapter->Registers && Address <= Adapter->RegistersLength - Size)
        return TRUE;

    Adapter->IoError = TRUE;
    return FALSE;
}

UCHAR
RtwRead8(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(UCHAR)))
        return 0xFF;
    return READ_REGISTER_UCHAR(Adapter->Registers + Address);
}

USHORT
RtwRead16(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(USHORT)))
        return 0xFFFF;
    return READ_REGISTER_USHORT((PUSHORT)(Adapter->Registers + Address));
}

ULONG
RtwRead32(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address)
{
    if (!RtwPciValid(Adapter, Address, sizeof(ULONG)))
        return 0xFFFFFFFF;
    return READ_REGISTER_ULONG((PULONG)(Adapter->Registers + Address));
}

VOID
RtwWrite8(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ UCHAR Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(UCHAR)))
        WRITE_REGISTER_UCHAR(Adapter->Registers + Address, Value);
}

VOID
RtwWrite16(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ USHORT Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(USHORT)))
        WRITE_REGISTER_USHORT((PUSHORT)(Adapter->Registers + Address), Value);
}

VOID
RtwWrite32(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Address,
    _In_ ULONG Value)
{
    if (RtwPciValid(Adapter, Address, sizeof(ULONG)))
        WRITE_REGISTER_ULONG((PULONG)(Adapter->Registers + Address), Value);
}

static
VOID
NTAPI
RtwPciProcessSgList(
    _In_ PDEVICE_OBJECT DeviceObject,
    _In_ PVOID Reserved,
    _In_ PSCATTER_GATHER_LIST ScatterGatherList,
    _In_ PVOID Context)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Reserved);
    UNREFERENCED_PARAMETER(ScatterGatherList);
    UNREFERENCED_PARAMETER(Context);
}

static
BOOLEAN
RtwPciAllocate(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Length,
    _Out_ PUCHAR *Va,
    _Out_ PNDIS_PHYSICAL_ADDRESS Pa)
{
    NdisMAllocateSharedMemory(Adapter->MiniportAdapterHandle, Length, FALSE, (PVOID *)Va, Pa);
    if (!*Va)
        return FALSE;
    RtlZeroMemory(*Va, Length);
    return TRUE;
}

static
VOID
RtwPciFree(
    _In_ PRTW_ADAPTER Adapter,
    _In_ ULONG Length,
    _Inout_ PUCHAR *Va,
    _In_ NDIS_PHYSICAL_ADDRESS Pa)
{
    if (*Va)
    {
        NdisMFreeSharedMemory(Adapter->MiniportAdapterHandle, Length, FALSE, *Va, Pa);
        *Va = NULL;
    }
}

static
NTSTATUS
RtwPciAllocateRings(
    _In_ PRTW_ADAPTER Adapter)
{
    NDIS_SG_DMA_DESCRIPTION Dma;
    NDIS_PHYSICAL_ADDRESS Pa;
    PRTW_PCI_RING Ring;
    NDIS_STATUS Status;
    ULONG i, j;

    RtlZeroMemory(&Dma, sizeof(Dma));
    Dma.Header.Type = NDIS_OBJECT_TYPE_SG_DMA_DESCRIPTION;
    Dma.Header.Revision = NDIS_SG_DMA_DESCRIPTION_REVISION_1;
    Dma.Header.Size = NDIS_SIZEOF_SG_DMA_DESCRIPTION_REVISION_1;
    Dma.MaximumPhysicalMapping = RTW_TX_BUFFER_SIZE;
    Dma.ProcessSGListHandler = RtwPciProcessSgList;
    Status = NdisMRegisterScatterGatherDma(Adapter->MiniportAdapterHandle, &Dma, &Adapter->DmaHandle);
    if (Status != NDIS_STATUS_SUCCESS)
    {
        DPRINT1("RTW8852BE: DMA registration failed 0x%08lx\n", Status);
        Adapter->DmaHandle = NULL;
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    for (i = 0; i < RTW_PCI_TX_RINGS; i++)
    {
        Ring = &Adapter->PciTx[i];
        Ring->Length = RTW_PCI_TX_RING_LENGTH;
        if (!RtwPciAllocate(Adapter, Ring->Length * RTW_PCI_BD_LENGTH, &Ring->Descriptors, &Ring->DescriptorsPa))
            return STATUS_INSUFFICIENT_RESOURCES;
    }

    Ring = &Adapter->PciTx[RTW_PCI_CH12_RING];
    Ring->BufferSize = RTW_TX_BUFFER_SIZE;
    if (!RtwPciAllocate(Adapter, Ring->BufferSize, &Ring->Buffers, &Ring->BuffersPa))
        return STATUS_INSUFFICIENT_RESOURCES;

    for (i = 0; i < RTW_PCI_RX_RINGS; i++)
    {
        Ring = &Adapter->PciRx[i];
        Ring->Length = RTW_PCI_RX_RING_LENGTH;
        Ring->BufferSize = RTW_PCI_RX_BUFFER_SIZE;
        if (!RtwPciAllocate(Adapter, Ring->Length * RTW_PCI_BD_LENGTH, &Ring->Descriptors, &Ring->DescriptorsPa) ||
            !RtwPciAllocate(Adapter, Ring->Length * Ring->BufferSize, &Ring->Buffers, &Ring->BuffersPa))
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        for (j = 0; j < Ring->Length; j++)
        {
            Pa.QuadPart = Ring->BuffersPa.QuadPart + (LONGLONG)j * Ring->BufferSize;
            RtwPciPutBd(Ring->Descriptors + j * RTW_PCI_BD_LENGTH, (USHORT)Ring->BufferSize, 0, (ULONGLONG)Pa.QuadPart);
        }
    }

    return STATUS_SUCCESS;
}

static
VOID
RtwPciFreeRings(
    _In_ PRTW_ADAPTER Adapter)
{
    PRTW_PCI_RING Ring;
    ULONG i;

    for (i = 0; i < RTW_PCI_TX_RINGS; i++)
    {
        Ring = &Adapter->PciTx[i];
        RtwPciFree(Adapter, Ring->Length * RTW_PCI_BD_LENGTH, &Ring->Descriptors, Ring->DescriptorsPa);
        RtwPciFree(Adapter, Ring->BufferSize, &Ring->Buffers, Ring->BuffersPa);
    }

    for (i = 0; i < RTW_PCI_RX_RINGS; i++)
    {
        Ring = &Adapter->PciRx[i];
        RtwPciFree(Adapter, Ring->Length * RTW_PCI_BD_LENGTH, &Ring->Descriptors, Ring->DescriptorsPa);
        RtwPciFree(Adapter, Ring->Length * Ring->BufferSize, &Ring->Buffers, Ring->BuffersPa);
    }

    if (Adapter->DmaHandle)
    {
        NdisMDeregisterScatterGatherDma(Adapter->DmaHandle);
        Adapter->DmaHandle = NULL;
    }
}

NTSTATUS
RtwPciOpen(
    _In_ PRTW_ADAPTER Adapter)
{
    PCM_PARTIAL_RESOURCE_DESCRIPTOR Descriptor;
    NDIS_STATUS Status;
    ULONG i;

    KeInitializeMutex(&Adapter->IoLock, 0);
    ExInitializeFastMutex(&Adapter->TxLock);

    Adapter->TxBuffer = RtwAllocate(RTW_TX_BUFFER_SIZE);
    if (!Adapter->TxBuffer)
        return STATUS_INSUFFICIENT_RESOURCES;

    if (!Adapter->AllocatedResources)
        return STATUS_DEVICE_CONFIGURATION_ERROR;

    for (i = 0; i < Adapter->AllocatedResources->Count; i++)
    {
        Descriptor = &Adapter->AllocatedResources->PartialDescriptors[i];
        if (Descriptor->Type != CmResourceTypeMemory || Descriptor->u.Memory.Length < 0x10000)
            continue;

        Status = NdisMMapIoSpace((PVOID *)&Adapter->Registers,
                                 Adapter->MiniportAdapterHandle,
                                 Descriptor->u.Memory.Start,
                                 Descriptor->u.Memory.Length);
        if (Status != NDIS_STATUS_SUCCESS)
        {
            DPRINT1("RTW8852BE: mapping the register window failed 0x%08lx\n", Status);
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        Adapter->RegistersLength = Descriptor->u.Memory.Length;
        DPRINT1("RTW8852BE: registers at %I64x, %lu KB\n",
                Descriptor->u.Memory.Start.QuadPart, Adapter->RegistersLength / 1024);
        return RtwPciAllocateRings(Adapter);
    }

    DPRINT1("RTW8852BE: no register window among %lu resources\n", Adapter->AllocatedResources->Count);
    return STATUS_DEVICE_CONFIGURATION_ERROR;
}

VOID
RtwPciClose(
    _In_ PRTW_ADAPTER Adapter)
{
    RtwPciFreeRings(Adapter);
    RtwFree(Adapter->TxBuffer);
    Adapter->TxBuffer = NULL;
    if (Adapter->Registers)
    {
        NdisMUnmapIoSpace(Adapter->MiniportAdapterHandle, Adapter->Registers, Adapter->RegistersLength);
        Adapter->Registers = NULL;
        Adapter->RegistersLength = 0;
    }
}

static
VOID
RtwPciResetRings(
    _In_ PRTW_ADAPTER Adapter)
{
    const RTW_PCI_TX_CHANNEL *Tx;
    const RTW_PCI_RX_CHANNEL *Rx;
    PRTW_PCI_RING Ring;
    ULONG i;

    for (i = 0; i < RTW_PCI_TX_RINGS; i++)
    {
        Tx = &RtwPciTxChannels[i];
        Ring = &Adapter->PciTx[i];
        Ring->Wp = 0;
        RtwWrite16(Adapter, Tx->Num, Ring->Length);
        RtwWrite32(Adapter, Tx->Bdram,
                   Tx->BdramStart | ((ULONG)Tx->BdramMax << 8) | ((ULONG)Tx->BdramMin << 16));
        RtwWrite32(Adapter, Tx->Desa, Ring->DescriptorsPa.LowPart);
        RtwWrite32(Adapter, Tx->Desa + 4, (ULONG)Ring->DescriptorsPa.HighPart);
    }

    for (i = 0; i < RTW_PCI_RX_RINGS; i++)
    {
        Rx = &RtwPciRxChannels[i];
        Ring = &Adapter->PciRx[i];
        Ring->Wp = 0;
        RtwWrite16(Adapter, Rx->Num, Ring->Length);
        RtwWrite32(Adapter, Rx->Desa, Ring->DescriptorsPa.LowPart);
        RtwWrite32(Adapter, Rx->Desa + 4, (ULONG)Ring->DescriptorsPa.HighPart);
    }
}

static
VOID
RtwPciControlDma(
    _In_ PRTW_ADAPTER Adapter,
    _In_ BOOLEAN Enable)
{
    if (Enable)
    {
        RtwWrite32Clear(Adapter, R_AX_PCIE_DMA_STOP1, B_AX_STOP_PCIEIO);
        RtwWrite32Set(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_RXHCI_EN | B_AX_TXHCI_EN);
    }
    else
    {
        RtwWrite32Set(Adapter, R_AX_PCIE_DMA_STOP1, B_AX_STOP_PCIEIO);
        RtwWrite32Clear(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_RXHCI_EN | B_AX_TXHCI_EN);
    }
}

NTSTATUS
RtwPciPreInit(
    _In_ PRTW_ADAPTER Adapter)
{
    NTSTATUS Status;
    ULONG Value;

    RtwWrite32Clear(Adapter, R_AX_PCIE_PS_CTRL, B_AX_L1OFF_PWR_OFF_EN);
    RtwWrite32Clear(Adapter, R_AX_SYS_PW_CTRL, B_AX_PSUS_OFF_CAPC_EN);
    RtwWrite32Set(Adapter, R_AX_SYS_SDIO_CTRL, B_AX_PCIE_DIS_L2_CTRL_LDO_HCI);
    RtwWrite32Clear(Adapter, R_AX_SYS_SDIO_CTRL, B_AX_PCIE_DIS_WLSUS_AFT_PDN);
    /* TODO: PCIe PHY tuning over MDIO (CMU enable delay, auto-K, reference clock calibration) */
    RtwWrite32Set(Adapter, R_AX_HCI_OPT_CTRL, BIT_WAKE_CTRL);
    RtwWrite32Clear(Adapter, R_AX_PCIE_EXP_CTRL, B_AX_SIC_EN_FORCE_CLKREQ);

    Value = RtwRead32(Adapter, R_AX_LBC_WATCHDOG);
    Value = (Value & ~B_AX_LBC_TIMER) | (RTW_PCI_LBC_TIMER_2MS << 4) | B_AX_LBC_FLAG | B_AX_LBC_EN;
    RtwWrite32(Adapter, R_AX_LBC_WATCHDOG, Value);

    RtwWrite32Set(Adapter, R_AX_PCIE_DBG_CTRL, B_AX_ASFF_FULL_NO_STK | B_AX_EN_STUCK_DBG);
    RtwWrite32Mask(Adapter, R_AX_PCIE_EXP_CTRL, B_AX_EN_STUCK_DBG | B_AX_ASFF_FULL_NO_STK, B_AX_EN_STUCK_DBG);
    RtwWrite32Set(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_PCIE_TXRST_KEEP_REG | B_AX_PCIE_RXRST_KEEP_REG);

    RtwWrite32Set(Adapter, R_AX_PCIE_DMA_STOP1, B_AX_STOP_WPDMA);
    RtwPciControlDma(Adapter, FALSE);

    Status = RtwPoll32(Adapter, R_AX_PCIE_DMA_BUSY1, B_AX_DMA_BUSY1_CHECK_V1, 0, 100);
    if (NT_SUCCESS(Status))
        Status = RtwPoll32(Adapter, R_AX_PCIE_DMA_BUSY1, B_AX_RXQ_BUSY | B_AX_RPQ_BUSY, 0, 100);
    if (!NT_SUCCESS(Status))
    {
        DPRINT1("RTW8852BE: DMA did not go idle, busy 0x%08lx\n", RtwRead32(Adapter, R_AX_PCIE_DMA_BUSY1));
        return Status;
    }

    RtwWrite32Set(Adapter, R_AX_TXBD_RWPTR_CLR1, B_AX_CLR_TXBD_ALL_IDX);
    RtwWrite32Set(Adapter, R_AX_RXBD_RWPTR_CLR, B_AX_CLR_RXQ_IDX | B_AX_CLR_RPQ_IDX);

    RtwWrite32Clear(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_RXBD_MODE);
    RtwWrite32Mask(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_PCIE_MAX_TXDMA_MASK, RTW_PCI_TX_BURST_2048B);
    RtwWrite32Mask(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_PCIE_MAX_RXDMA_MASK, RTW_PCI_RX_BURST_128B);
    RtwWrite32Set(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_LATENCY_CONTROL);
    RtwWrite32Mask(Adapter, R_AX_PCIE_EXP_CTRL, B_AX_MAX_TAG_NUM, RTW_PCI_TAG_NUM_8);
    RtwWrite32Mask(Adapter, R_AX_PCIE_INIT_CFG2, B_AX_WD_ITVL_IDLE, RTW_PCI_WD_DMA_INTVL_256NS);
    RtwWrite32Mask(Adapter, R_AX_PCIE_INIT_CFG2, B_AX_WD_ITVL_ACT, RTW_PCI_WD_DMA_INTVL_256NS);
    RtwWrite32Set(Adapter, R_AX_TX_ADDRESS_INFO_MODE_SETTING, B_AX_HOST_ADDR_INFO_8B_SEL);
    RtwWrite32Clear(Adapter, R_AX_PKTIN_SETTING, B_AX_WD_ADDR_INFO_LENGTH);

    RtwPciResetRings(Adapter);

    RtwWrite32Set(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_RST_BDRAM);
    Status = RtwPoll32(Adapter, R_AX_PCIE_INIT_CFG1, B_AX_RST_BDRAM, 0, 100);
    if (!NT_SUCCESS(Status))
    {
        DPRINT1("RTW8852BE: BD RAM reset did not complete\n");
        return Status;
    }

    RtwWrite32Set(Adapter, R_AX_PCIE_DMA_STOP1, B_AX_TX_STOP1_MASK_V1);
    RtwWrite32Clear(Adapter, R_AX_PCIE_DMA_STOP1, B_AX_STOP_CH12);
    RtwPciControlDma(Adapter, TRUE);
    return STATUS_SUCCESS;
}

NTSTATUS
RtwPciWritePacket(
    _In_ PRTW_ADAPTER Adapter,
    _In_ UCHAR Channel,
    _In_ ULONG Length)
{
    const RTW_PCI_TX_CHANNEL *Tx = &RtwPciTxChannels[RTW_PCI_CH12_RING];
    PRTW_PCI_RING Ring = &Adapter->PciTx[RTW_PCI_CH12_RING];
    ULONG Elapsed, HwIndex;

    if (Channel != RTW_DMA_CH_H2C)
        return STATUS_NOT_IMPLEMENTED;
    if (!Ring->Buffers || Length > Ring->BufferSize)
        return STATUS_INVALID_PARAMETER;

    RtlCopyMemory(Ring->Buffers, Adapter->TxBuffer, Length);
    RtwPciPutBd(Ring->Descriptors + Ring->Wp * RTW_PCI_BD_LENGTH, (USHORT)Length, RTW_PCI_TXBD_OPT_LS,
                (ULONGLONG)Ring->BuffersPa.QuadPart);
    KeMemoryBarrier();

    Ring->Wp = (USHORT)((Ring->Wp + 1) % Ring->Length);
    RtwWrite16(Adapter, Tx->Idx, Ring->Wp);

    for (Elapsed = 0; ; Elapsed += 10)
    {
        HwIndex = (RtwRead32(Adapter, Tx->Idx) & B_AX_TXBD_HW_IDX_MASK) >> 16;
        if (HwIndex == Ring->Wp)
            return STATUS_SUCCESS;
        if (Adapter->IoError || Elapsed >= RTW_PCI_TX_POLL_US)
            break;
        KeStallExecutionProcessor(10);
    }

    DPRINT1("RTW8852BE: H2C DMA stalled, host %u hardware %lu\n", Ring->Wp, HwIndex);
    return STATUS_IO_TIMEOUT;
}

NTSTATUS
RtwStartRx(
    _In_ PRTW_ADAPTER Adapter)
{
    UNREFERENCED_PARAMETER(Adapter);

    return STATUS_NOT_IMPLEMENTED;
}

VOID
RtwStopRx(
    _In_ PRTW_ADAPTER Adapter)
{
    UNREFERENCED_PARAMETER(Adapter);
}
