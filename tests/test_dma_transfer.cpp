#include "cpu.h"
#include <iostream>


void CPU::run_read_write_test()
{
  //milestone3:
  std::cout<<"\n";
  transaction_write_memory(0x100,0x11111111,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x104,0x22222222,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x108,0x33333333,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x10C,0x44444444,tlm::TLM_WRITE_COMMAND);
  transaction_write_memory(0x110,0x88888888,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";


  //milestone1:
  uint32_t transfer_size =10;
  std::cout<<"CPU: configuring DMA"<<"\n";
  write_dma_reg(SRC_ADDR_REG_OFFSET,0x100,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET,0x300,tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET,transfer_size,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n"<<"\n";

  //milestone2
  std::cout<<"CPU: starting DMA"<<"\n";
  write_dma_reg(CONTROL_REG_OFFSET,1,tlm::TLM_WRITE_COMMAND);
  std::cout<<"\n";


  // Second request: valid transfer
  std::cout << "\nCPU: Configuring DMA again\n";
  transfer_size =12;
  write_dma_reg(SRC_ADDR_REG_OFFSET, 0x100, tlm::TLM_WRITE_COMMAND);
  write_dma_reg(DST_ADDR_REG_OFFSET, 0x300, tlm::TLM_WRITE_COMMAND);
  write_dma_reg(TRANSFER_SZ_REG_OFFSET, transfer_size, tlm::TLM_WRITE_COMMAND);

  std::cout << "CPU: Starting DMA again\n";

  write_dma_reg(CONTROL_REG_OFFSET, 1, tlm::TLM_WRITE_COMMAND);
  
  //Verify destination data
  int status;
  do
  {
    status = read_dma_reg(STATUS_REG_OFFSET, tlm::TLM_READ_COMMAND);

    if (status == 3)
    {
      std::cout << "CPU: DMA transfer failed\n";
      return;
    }

    if (status != 2)
    {
      wait(10, SC_NS);
    }

  } while (status != 2);
  
  // Runs once as soon as status == 2
  int num_transfers = transfer_size/4;
  uint32_t values[]{0x11111111, 0x22222222, 0x33333333,0x44444444,0x88888888};
  uint32_t dest_addr = 0x300;
  for (int i = 0; i < num_transfers; i++)
  {
    transaction_read_memory(dest_addr, 4, values[i], tlm::TLM_READ_COMMAND);
    dest_addr += 4;
  }





  


  // std::cout<<"current status"<<"\n";
  // read_dma_reg(STATUS_REG_OFFSET,0,tlm::TLM_READ_COMMAND);
  // std::cout<<"\n"<<"\n";

  // std::cout<<"CPU: Testing invalid command "<<"\n";
  // write_dma_reg(0x00,0x87,tlm::TLM_IGNORE_COMMAND);
  // std::cout<<"\n"<<"\n";

  // std::cout<<"CPU: Testing invalid register access"<<"\n";
  // read_dma_reg(0x000987,0x987,tlm::TLM_READ_COMMAND);
  // std::cout<<"\n"<<"\n";

  // std::cout<<"Testing invalid status"<<"\n";
  // read_dma_reg(STATUS_REG_OFFSET,0,tlm::TLM_READ_COMMAND);
  // std::cout<<"\n"<<"\n";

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

  std::cout<<sc_time_stamp() <<":" <<sc_delta_count() <<"  CPU: Initializing source memory"<<"\n";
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

  if(address == STATUS_REG_OFFSET)
  {
    switch(data)
    {
      case 0: //std::cout<<"STATUS = IDLE"<<"\n";
      return data;

      case 1: //std::cout<<"STATUS = BUSY"<<"\n";
      return data;

      case 2: //std::cout<<"STATUS = COMPLETE"<<"\n";
      return data;

      case 3: std::cout<<"STATUS = ERROR"<<"\n";
      return data;

      default: std::cout<<"INVALID"<<"\n";
      return data;
    }

  }
  return 0;
  

}
  






