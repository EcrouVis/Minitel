#include "circuit/SRAM_64k.h"

#include <cstdio>
void SRAM_64k::ALChangeIn(unsigned char a){
	this->address&=0xFF00;
	this->address|=(unsigned short)a;
	this->updateState();
}
void SRAM_64k::AHChangeIn(unsigned char a){
	this->address&=0x00FF;
	this->address|=((unsigned short)a)<<8;
	this->updateState();
}
void SRAM_64k::DChangeIn(unsigned char d){
	this->data=d;
	this->updateState();
}
void SRAM_64k::nOEChangeIn(bool b){
	this->nOE=b;
	this->updateState();
}
void SRAM_64k::nWEChangeIn(bool b){
	this->nWE=b;
	this->updateState();
}
void SRAM_64k::nCSChangeIn(bool b){
	this->nCS=b;
	this->updateState();
}
void SRAM_64k::subscribeD(std::function<void(unsigned char)> f){
	this->sendD=f;
}
void SRAM_64k::updateState(){
	if (!this->nCS){
		if (!this->nWE){
			this->RAM[this->address].store(this->data,std::memory_order_relaxed);
			this->last_memory_operation.store(this->address+ERAM_SIZE,std::memory_order_relaxed);
		}
		else if (!this->nOE){
			unsigned char d=this->RAM[this->address].load(std::memory_order_relaxed);
			this->last_memory_operation.store(this->address,std::memory_order_relaxed);
			if (this->data!=d){//avoid feedback loop
				this->sendD(d);
			}
		}
	}
}

void SRAM_64k::copy(unsigned char* array){
	for (int i=0;i<ERAM_SIZE;i++){
		array[i]=this->RAM[i].load(std::memory_order_relaxed);
	}
}
void SRAM_64k::set(unsigned char* array){
	for (int i=0;i<ERAM_SIZE;i++){
		this->RAM[i].store(array[i],std::memory_order_relaxed);
	}
}