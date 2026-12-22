#ifndef MINITEL_MODULENETWORK_H
#define MINITEL_MODULENETWORK_H
#include <cstdio>
#include <queue>
#include <mutex>
#include <atomic>
#include <ixwebsocket/IXWebSocket.h>
#include "circuit/DIN5/vdt.h"
#include "encoding.h"

#include "desktop/thread_affinity.h"

class SimplifiedMinitelNetworkApp{
	public:
		virtual void CLKCallback(){}
		virtual void RxCallback(unsigned char d)=0;
		virtual void RxWaitCallback(){};//to send data by packets
		virtual void TxQueueEmptyCallback(){}
		virtual void PTCallback(bool b)=0;
		virtual void PWRCallback(bool b){};
		bool getPTout(){
			return this->PTout;
		}
		virtual bool TxEmpty(){return true;}
		virtual unsigned char TxPop(){return 0;}
	protected:
		bool PTout=true;
};
class SimplifiedMinitelNetwork{//TODO: slave process not implemented
	public://TODO: baudrate change can be interpreted when it should not
		void RxChangeIn(bool b){
			if (b!=this->Rx){
				this->Rx=b;
			}
		}
		void PTChangeIn(bool b){//don't call sendPT when reacting to PTChangeIn to avoid PT state desync between IC
			if (b!=this->PT){
				this->PT=b;
				for (SimplifiedMinitelNetworkApp* app: this->Apps){
					app->PTCallback(b);
				}
				if (b) this->baudrate_div=BPS_1200;
			}
		}
		void PWRChangeIn(bool b){
			if (b!=this->PWR){
				this->PWR=b;
				for (SimplifiedMinitelNetworkApp* app: this->Apps){
					app->PWRCallback(b);
				}
				this->sendPT(true);
			}
		}
		void CLKTickIn9600Hz(){
			this->serial_clk++;
			if (this->serial_clk>=this->baudrate_div){
				this->serial_clk=0;
				this->SerialClockTick();
			}
			/*for (SimplifiedMinitelNetworkApp* app: this->Apps){
				app->CLKCallback();
			}*/
			if (this->AppSelected==NULL){
				for (SimplifiedMinitelNetworkApp* app: this->Apps){
					if(!app->getPTout()){
						this->AppSelected=app;
						this->sendPT(false);
						break;
					}
				}
			}
			else this->AppSelected->CLKCallback();
			
			if (this->AppSelected!=NULL&&this->AppSelected->getPTout()){
				this->AppSelected=NULL;
				for (SimplifiedMinitelNetworkApp* app: this->Apps){
					if(!app->getPTout()){
						this->AppSelected=app;
						break;
					}
				}
				if (this->AppSelected==NULL) this->sendPT(true);
			}
		}
		void subscribeTx(std::function<void(bool)> f){
			this->sendTx=f;
		}
		void subscribePT(std::function<void(bool)> f){
			this->sendPT=f;
		}
		void registerApp(SimplifiedMinitelNetworkApp* app){
			this->Apps.push_back(app);
		}
		
	private:
		std::vector<SimplifiedMinitelNetworkApp*> Apps;
		bool Rx=false;
		bool Rx_prev=false;
		unsigned char Rx_buf=0;
		unsigned char Tx_buf=0;
		SimplifiedMinitelNetworkApp* AppSelected=NULL;
		
		bool PT=false;
		bool PWR=false;
		std::function<void(bool)> sendPT=[](bool b){};
		std::function<void(bool)> sendTx=[](bool b){};
		unsigned char serial_clk=0;
		
		enum Baudrate{
			BPS_9600=1,
			BPS_4800=2,
			BPS_1200=8,
			BPS_300=32
		};
		
		enum Baudrate baudrate_div=this->BPS_1200;
		unsigned char rx_step=0;
		unsigned char tx_step=0;
		constexpr static unsigned char cmd_baudrate[3]={0x1B,0x3A,0xEB};
		unsigned char cmd_baudrate_step=0;
		enum Baudrate next_baudrate;
		unsigned char rx_wait=0;
		
		void SerialClockTick(){
			switch(this->rx_step){
				case 0:
					if (this->Rx_prev&&(!this->Rx)) this->rx_step++;
					else if (this->rx_wait!=0){
						if (this->rx_wait==1){
							for (SimplifiedMinitelNetworkApp* app: this->Apps){
								app->RxWaitCallback();
							}
						}
						this->rx_wait--;
					}
					break;
				default:
					this->Rx_buf=(this->Rx_buf>>1)|(this->Rx?0x80:0);
					this->rx_step++;
					break;
				case 9:
					this->rx_step=0;
					for (SimplifiedMinitelNetworkApp* app: this->Apps){
						app->RxCallback(this->Rx_buf);
					}
					this->rx_wait=10;
					break;
			}
			this->Rx_prev=this->Rx;
			switch (this->tx_step){
				case 0:
					if (this->AppSelected!=NULL&&!this->AppSelected->TxEmpty()){
						this->Tx_buf=this->AppSelected->TxPop();
						switch (this->cmd_baudrate_step){
							case 3:
								switch (this->Tx_buf){
									case 0xD2:this->next_baudrate=BPS_300;this->cmd_baudrate_step++;break;
									case 0xE4:this->next_baudrate=BPS_1200;this->cmd_baudrate_step++;break;
									case 0xF6:this->next_baudrate=BPS_4800;this->cmd_baudrate_step++;break;
									case 0xFF:this->next_baudrate=BPS_9600;this->cmd_baudrate_step++;break;
									default:this->cmd_baudrate_step=((this->Tx_buf==this->cmd_baudrate[0])?1:0);break;
								}
								break;
							default:
								if (this->Tx_buf==this->cmd_baudrate[this->cmd_baudrate_step]) this->cmd_baudrate_step++;
								else this->cmd_baudrate_step=((this->Tx_buf==this->cmd_baudrate[0])?1:0);
								break;
						}
						
						this->sendTx(false);
						this->tx_step++;
					}
					break;
				default:
					this->sendTx((bool)(this->Tx_buf&1));
					this->Tx_buf=this->Tx_buf>>1;
					this->tx_step++;
					break;
				case 9:
					this->sendTx(true);
					this->tx_step++;
					break;
				case 10://2 bits stop
					if (this->AppSelected->TxEmpty()) this->AppSelected->TxQueueEmptyCallback();
					this->tx_step=0;
					if (this->cmd_baudrate_step>=4){//must be here and not at case 0 -> timming issues from 300Bd to 9600Bd (start bit missed)
						this->baudrate_div=this->next_baudrate;
						this->cmd_baudrate_step=0;
					}
					break;
			}
		}
};
#endif