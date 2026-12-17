#include "cpu.h"
#include <iostream>


void CPU::run_read_write_test()
{
  test_dma_transaction_with_interrupt_enabled();
  wait(cpu_conti_nxt_test);

  // reset_and_trigger_dma_trans();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_busy();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_invalid_source();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_invalid_destination();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_source_boundary_crossing();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_destination_boundary_crossing();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_zero_transfer_size();
  // wait(cpu_verify_conti_nxt_test);

  // test_dma_transaction_with_invalid_burst_size();
  // wait(cpu_verify_conti_nxt_test);

  test_dma_transaction_with_tranfsize_not_divisible_burstsize();
  wait(cpu_verify_conti_nxt_test);
}

void CPU::transaction_write_memory(uint32_t address,uint32_t data,tlm::tlm_command cmd)
{
  tlm::tlm_generic_payload trans;
  sc_time delay = SC_ZERO_TIME;

  //write
  trans.set_command(cmd);
  trans.set_address(address);
  trans.set_data_ptr(reinterpret_cast<unsigned char*>(&data));
  trans.set_data_length(sizeof(data));
  trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
  
  cpu_init_mem_sckt->b_transport(trans,delay);
  wait(delay);

  if(trans.is_response_error())
  {
    std::string error_msg ="Transcation failed with status: " +std::string(trans.get_response_string());
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU: "  <<error_msg.c_str()<<"\n";
  }
}

void CPU::transaction_read_memory(uint32_t address,int d_len,uint32_t value,tlm::tlm_command cmd)
{
  
  unsigned char data[d_len]{};

  tlm::tlm_generic_payload trans;
  sc_time delay = SC_ZERO_TIME;

  trans.set_command(cmd);
  trans.set_address(address);
  trans.set_data_ptr(data);
  trans.set_data_length(sizeof(data));
  trans.set_response_status( tlm::TLM_INCOMPLETE_RESPONSE );

  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU: Reading destination memory"<<"\n";
  cpu_init_mem_sckt->b_transport(trans,delay);
  wait(delay);

  if (trans.is_response_error())
  {
    std::string error_msg = "Transaction failed with status: " + std::string(trans.get_response_string());
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU :" << error_msg.c_str()<<"\n";
    return;
  } 
  
  if(d_len == 0 )
  {
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU : Cant verify"<<"\n";
  }
  else if (std::memcmp(data,&value, d_len) == 0)
  {
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU : Verification successful"<<"\n";
  }
  else
  {
    SC_REPORT_ERROR("TLM-2", "data verification failed");
  }
}


void CPU::write_dma_reg(uint32_t address,uint32_t data,tlm::tlm_command cmd)
{
  tlm::tlm_generic_payload trans;
  sc_time delay = SC_ZERO_TIME;

  //write
  trans.set_command(cmd);
  trans.set_address(address);
  trans.set_data_ptr(reinterpret_cast<unsigned char*>(&data));
  trans.set_data_length(sizeof(data));
  trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
 
  cpu_init_dma_sckt->b_transport(trans,delay);
  wait(delay);

  if(trans.is_response_error())
  {
    std::string error_msg ="Transcation failed with status: " +std::string(trans.get_response_string());
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU: "  <<error_msg.c_str()<<"\n";
  }
}

int CPU::read_dma_reg(uint32_t address, tlm::tlm_command cmd)
{
  uint32_t data{};

  tlm::tlm_generic_payload trans;
  sc_time delay = SC_ZERO_TIME;

  trans.set_command(cmd);
  trans.set_address(address);
  trans.set_data_ptr(reinterpret_cast<unsigned char*>(&data));
  trans.set_data_length(sizeof(data));
  trans.set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

  cpu_init_dma_sckt->b_transport(trans,delay);
  wait(delay);
  
  if (trans.is_response_error())
  {
    std::string error_msg = "Transaction failed with status: " + std::string(trans.get_response_string());
    std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<" CPU :" << error_msg.c_str()<<"\n";
  } 

  return data;
}
  
void CPU::cpu_interrupt_handler()
{
  while(true)
  {
    wait(irq.posedge_event());
    std::cout<<"CPU: Interrupt received! "<<"\n";
    
    //status of dma
    int status = read_dma_reg(STATUS_REG_OFFSET, tlm::TLM_READ_COMMAND);
    if (status == 2)
    {
      std::cout<<"CPU: STATUS = COMPLETE"<<"\n";
    }
    else
    {
      std::cout<<"CPU: STATUS = ERROR" <<"\n";
    }

    //interupt status
    int int_status = read_dma_reg(INT_STATUS_REG_OFFSET, tlm::TLM_READ_COMMAND);
    if(int_status & (1u << 0))
    {
      std::cout<<"CPU: INT_STATUS = transfer complete"<<"\n";
    }
    if(int_status & (1u << 1))
    {
      std::cout<<"CPU: INT_STATUS = Transfer error "<<"\n";
      std::cout<<"CPU: DMA transfer failed"<<"\n";
    }


    //clear
    std::cout<<"CPU: clearing interrupt"<<"\n";
    write_dma_reg(INT_STATUS_REG_OFFSET,0,tlm::TLM_WRITE_COMMAND);

    if(status == 2)
    {
      uint32_t transfer_size = 16;
      int num_transfers = transfer_size/4;
      uint32_t values[]{0x11111111,0x22222222,0x33333333,0x44444444};
      uint32_t dest_addr = 0x300;
      for (int i = 0; i < num_transfers; i++)
      {
        transaction_read_memory(dest_addr, 4, values[i], tlm::TLM_READ_COMMAND);
        dest_addr += 4;
      } 
    } 
    cpu_verify_conti_nxt_test.notify();
  }
}

//poll status function if interrput_enabled is 0:
void CPU::poll_status()
{
  uint32_t control_int_enable = read_dma_reg(CONTROL_REG_OFFSET, tlm::TLM_READ_COMMAND);
  
  //checking if interrupt is not enabled
  if(!(control_int_enable & (1u << 2)))
  {
    int status;
    do{
      status = read_dma_reg(STATUS_REG_OFFSET, tlm::TLM_READ_COMMAND);

      if (status == 3)
      {
        std::cout << "CPU: DMA transfer failed\n";
        cpu_conti_nxt_test.notify();
        return;
      }

      if (status != 2)
      {
        wait(10, SC_NS);
      }

    } while (status != 2);
    
    std::cout<<"CPU: No interrupt received"<<"\n";
    std::cout<<"CPU: STATUS = COMPLETE"<<"\n";

    cpu_conti_nxt_test.notify();
  }

}


//TEST CASES:
void CPU::test_dma_transaction_with_interrupt_enabled()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,16,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";

  //When interrupt is not enabled poll status register
  poll_status();
}

void CPU::reset_and_trigger_dma_trans()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<"CPU: Reset DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,2,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";

  //check if reset is done 
  if(read_dma_reg(STATUS_REG_OFFSET,tlm::TLM_READ_COMMAND) == 0)
      std::cout<<"CPU : Reset completed"<<"\n";
  std::cout<<"\n";

  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x200,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x204,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x208,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x20C,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";
 
  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x200,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";

}

void CPU::test_dma_busy()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x104,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x33333333,tlm::TLM_WRITE_COMMAND);
  
  std::cout<<"\n"<<"\n";
 
  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x104,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x200,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,12,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";

  int status = read_dma_reg(STATUS_REG_OFFSET, tlm::TLM_READ_COMMAND);
  if(status == 1)
  {
    std::cout<<"CPU: STATUS = BUSY  "<<"\n";
    std::cout<<"CPU: Sending another START request  "<<"\n";
    write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
    std::cout<<"\n";
  }
}

void CPU::test_dma_transaction_with_invalid_source()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x400,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_invalid_destination()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x400,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_source_boundary_crossing()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x3FC,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x3FF,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x400,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x403,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  //The requested source range is 0x3FC–0x403.
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x3FC,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_destination_boundary_crossing()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
 
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  //The requested source range is 0x3FC–0x403.
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x3FC,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_zero_transfer_size()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"CPU: configuring DMA with zero transfer size"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,0,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,4,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_invalid_burst_size()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"CPU: configuring DMA "<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,12,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,6,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_transaction_with_tranfsize_not_divisible_burstsize()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x3FC,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x3FF,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x400,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x403,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA "<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,12,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(BURST_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";
}

void CPU::test_dma_with_channel()
{
  std::cout << "********** ********** ********** " << __func__ << " ********** ********** ********** \n";

  std::cout<<"\n";
  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x44444444,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(CH_0_SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(CH_0_DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(CH_0_TRANSFER_SZ_REG_OFFSET,16,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(CH_0_BURST_SZ_REG_OFFSET,8,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,5,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";

  //When interrupt is not enabled poll status register
  poll_status();
}





  

  






