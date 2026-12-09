#include "cpu.h"
#include <iostream>


void CPU::run_read_write_test()
{
  test_dma_transaction_with_interrupt_enabled();
  wait(dma_done_event);

  reset_and_trigger_dma_trans();
  wait(dma_done_event);

  test_dma_busy();
  wait(dma_done_event);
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
    dma_done_event.notify();
  }
}

//poll status function:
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
        dma_done_event.notify();
        return;
      }

      if (status != 2)
      {
        wait(10, SC_NS);
      }

    } while (status != 2);
    
    std::cout<<"CPU: No interrupt received"<<"\n";
    std::cout<<"CPU: STATUS = COMPLETE"<<"\n";

    dma_done_event.notify();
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
  






