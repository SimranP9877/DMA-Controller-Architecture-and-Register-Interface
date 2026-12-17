#ifndef CPU_H
#define CPU_H

#include<systemc>
#include<tlm.h>
#include<tlm_utils/simple_initiator_socket.h>

using namespace sc_core;
using namespace sc_dt;

#define CH_0_SRC_ADDR_REG_OFFSET    0x00
#define CH_0_DST_ADDR_REG_OFFSET    0x04
#define CH_0_TRANSFER_SZ_REG_OFFSET 0x08
#define CH_0_BURST_SZ_REG_OFFSET    0x0C
#define CH_0_CONTROL_REG_OFFSET     0x10
#define CH_0_STATUS_REG_OFFSET      0x14
#define CH_0_INT_STATUS_REG_OFFSET  0x18
#define CH_0_PRIORITY_REG_OFFSET    0x1C

#define CH_1_SRC_ADDR_REG_OFFSET    0x20
#define CH_1_DST_ADDR_REG_OFFSET    0x24
#define CH_1_TRANSFER_SZ_REG_OFFSET 0x28
#define CH_1_BURST_SZ_REG_OFFSET    0x2C
#define CH_1_CONTROL_REG_OFFSET     0x30
#define CH_1_STATUS_REG_OFFSET      0x34
#define CH_1_INT_STATUS_REG_OFFSET  0x38
#define CH_1_PRIORITY_REG_OFFSET    0x3C

class CPU : public sc_module
{
public:
  tlm_utils::simple_initiator_socket<CPU> cpu_init_mem_sckt;
  tlm_utils::simple_initiator_socket<CPU> cpu_init_dma_sckt;

  //CPU interrupt input port
  sc_in<bool> irq;

  //event
  sc_event cpu_conti_nxt_test;

  // enum status : uint32_t
  // {
  //   IDLE = 0,
  //   BUSY,
  //   COMPLETE,
  //   ERROR
  // };

public:
  SC_HAS_PROCESS(CPU);
  CPU(sc_module_name name);

  void run_read_write_test();
 
  //CPU to memory
  void transaction_read_memory(uint32_t address,int d_len,uint32_t value,tlm::tlm_command cmd);
  void transaction_write_memory(uint32_t address,uint32_t data,tlm::tlm_command cmd);

  //CPU to DMA
  void write_dma_reg(uint32_t address,unsigned int data,tlm::tlm_command cmd);
  int read_dma_reg(uint32_t address, tlm::tlm_command cmd);

  //interupt 
  void cpu_interrupt_handler();
  void poll_status();

  //testcases:
  void test_dma_transaction_with_interrupt_enabled();
  void reset_and_trigger_dma_trans();
  void test_dma_busy();
  void test_dma_transaction_with_invalid_source();
  void test_dma_transaction_with_invalid_destination();
  void test_dma_transaction_with_source_boundary_crossing();
  void test_dma_transaction_with_destination_boundary_crossing();
  void test_dma_transaction_with_zero_transfer_size();
  void test_dma_transaction_with_invalid_burst_size();
  void test_dma_transaction_with_tranfsize_not_divisible_burstsize();

  
};

#endif