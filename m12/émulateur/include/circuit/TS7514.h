#ifndef TS7514_H
#define TS7514_H
#include <functional>
#include <cstdio>
#include <atomic>
#include<complex>
#include <cmath>
#include "miniaudio/miniaudio.h"
#include "circuit/PhoneLine.h"
#include "compiler/macros.h"
#if defined(__x86_64__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
using namespace std::complex_literals;

class TS7514{//TODO: correct sample gains
	public:
		TS7514(){
			this->setSampleRate(48000);
		}
		~TS7514(){
			if (this->RxBufferSamples!=NULL) free(RxBufferSamples);
			if (this->RxConvFilter75bps1!=NULL) free(this->RxConvFilter75bps1);
			if (this->RxConvFilter75bps0!=NULL) free(this->RxConvFilter75bps0);
			if (this->RxConvFilter1200bps1!=NULL) free(this->RxConvFilter1200bps1);
			if (this->RxConvFilter1200bps0!=NULL) free(this->RxConvFilter1200bps0);
		}
		
		//std::atomic<float> buzzer_amplitude=0.;
		std::atomic_uchar REG[8];
		enum Constants{
			RPROG=0,
			RDTMF=1,
			RATE=2,
			RWLO=3,
			RPTF=4,
			RPRF=5,
			RHDL=6,
			RPRX=7
		};
		
		std::function<void(unsigned char)> debug_cmd=[](unsigned char b){};
		
		void Reset(){
			this->REG[this->RPROG].store(0,std::memory_order_relaxed);
			this->REG[this->RATE].store(0x0F,std::memory_order_relaxed);
			this->REG[this->RWLO].store(0x0C,std::memory_order_relaxed);
			this->REG[this->RPRF].store(0x01,std::memory_order_relaxed);
			this->REG[this->RPTF].store(0x00,std::memory_order_relaxed);
			this->REG[this->RHDL].store(0x00,std::memory_order_relaxed);
			this->REG[this->RPRX].store(0x00,std::memory_order_relaxed);
		}
		
		void MODEMnDTMFChangeIn(bool b){
			//if (b!=(this->MODEMnDTMF)) printf("MODEMnDTMF %i \n",(int)b);
			if (b&&(!this->MODEMnDTMF)&&(!this->MCnBC)) this->writeRegister();
			this->MODEMnDTMF=b;
			this->nRTS_buf=this->nRTS;
			if (this->nRTS){
				this->MODEMnDTMF_buf=this->MODEMnDTMF;
				this->updateTx();
				this->updateRx();
			}
		}
		void MCnBCChangeIn(bool b){
			//if (b!=(this->MCnBC)) printf("MCnBC %i \n",(int)b);
			if (b&&(!this->MCnBC)&&(!this->MODEMnDTMF)) this->writeRegister();
			this->MCnBC=b;
			this->nRTS_buf=this->nRTS;
			if (this->nRTS){
				this->MCnBC_buf=this->MCnBC;
				this->updateTx();
				this->updateRx();
			}
		}
		void TxDChangeIn(bool b){
			if (b!=this->TxD){ //printf("TxD %i \n",(int)b);
				this->TxD=b;
				if (this->MCnBC||this->MODEMnDTMF) this->updateTx();
			}
		}
		void nRTSChangeIn(bool b){
			//if (b!=(this->nRTS)) printf("nRTS %i \n",(int)b);
			if (this->MCnBC||this->MODEMnDTMF){
				this->MCnBC_buf=this->MCnBC;
				this->MODEMnDTMF_buf=this->MODEMnDTMF;
				if (b!=this->nRTS){
					this->nRTS=b;
					this->nRTS_buf=this->nRTS;
					this->updateTx();
				}
			}
			else{
				if ((!b)&&this->nRTS){
					this->input_register=(this->input_register>>1)|(this->TxD?0x80:0);
				}
				this->nRTS=b;
			}
			/*if (b){
				this->nRTS=b;
				if (this->MCnBC||this->MODEMnDTMF){
					this->MCnBC_buf=this->MCnBC;
					this->MODEMnDTMF_buf=this->MODEMnDTMF;
					this->nRTS_buf=this->nRTS;
					this->updateTx();
				}
			}
			else if ((!b)&&this->nRTS){
				this->nRTS=b;
				this->input_register=(this->input_register>>1)|(this->TxD?0x80:0);
			}
			else{
				this->nRTS=b;
			}*/
		}
		void ATxIChangeIn(bool b){
			//if (b!=this->ATxI) printf("ATxI %i \n",(int)b);
			if (b!=this->ATxI) this->ATxITimeout=this->ATxITimeoutMax;
			this->ATxI=b;
		}
		
		void subscribeRxD(std::function<void(bool)> f){
			this->sendRxD=f;
		}
		void subscribeWLO(std::function<void(bool)> f){
			this->sendWLO=f;
		}
		void subscribenDCD(std::function<void(bool)> f){
			this->sendnDCD=f;
		}
		void subscribeATO(std::function<void(unsigned short)> f){
			this->sendATO=f;
		}
		
		void RA2ChangeIn(unsigned short s){
			if (s!=this->Rx_dout){
				this->Rx_dout=s;
				this->updateRx();
			}
		}
		
		float getBuzzerSample(unsigned long sampleRate){
			float s=0;
			switch (this->REG[this->RWLO].load(std::memory_order_relaxed)&0x0C){
				case 0x00:
				{
					constexpr float ATx[4]={0.6309573444801932,0.19952623149688797,0.05623413251903491,0.015848931924611134};
										 //{pow(10.,-4./20.),  pow(10.,-14./20.),  pow(10.,-25./20.),  pow(10.,-36./20.)};
					s=ATx[this->REG[this->RWLO].load(std::memory_order_relaxed)&0x03]*this->TxInSample;
					break;
				}
				case 0x04:
				{
					constexpr float ARx[4]={0.5011872336272722,0.6309573444801932,0.19952623149688797,0.05623413251903491};
										 //{pow(10.,6./20.),   pow(10.,-4./20.),  pow(10.,-14./20.),  pow(10.,-25./20.)};
					s=ARx[this->REG[this->RWLO].load(std::memory_order_relaxed)&0x03]*this->RxSample;
					break;
				}
				case 0x08:
				{
					constexpr float ABuzzer[4]={1.,0.316227766,0.1,0.028183829};
					s=(this->buzzer_clock_tick*2>sampleRate?-1.:1.)*ABuzzer[this->REG[this->RWLO].load(std::memory_order_relaxed)&0x03];
					this->buzzer_clock_tick=(this->buzzer_clock_tick+2982)%sampleRate;
					break;
				}
				//case 0x0C:
				//	break;
			}
			return s;
		}
		
		float getTxOutSample(){
			constexpr float A[16]={0.7943282347242815,0.7079457843841379,0.6309573444801932,0.5623413251903491,0.5011872336272722,0.44668359215096315,0.3981071705534972,0.35481338923357547,0.31622776601683794,0.28183829312644537,0.251188643150958,0.22387211385683395,0.19952623149688797,0.1778279410038923,0,0};
								//{pow(10.,-2./20.), pow(10.,-3./20.), pow(10.,-4./20.), pow(10.,-5./20.), pow(10.,-6./20.), pow(10.,-7./20.),       pow(10.,-8./20.), pow(10.,-9./20.),pow(10.,-10./20.), pow(10.,-11./20.), pow(10.,-12./20.), pow(10.,-13./20.), pow(10.,-14./20.), pow(10.,-15./20.), 0, 0};
			
			float sample=this->ATxI_sample_out;
			float amp=A[this->REG[this->RATE].load(std::memory_order_relaxed)];
			sample+=amp*this->TxInSample;
			return sample;
		}
		
		void setRxSample(float s){
			unsigned char rprf=this->REG[this->RPRF].load(std::memory_order_relaxed);
			if ((rprf&0x03)==0x03){
				this->RxSample=0.01778279410038923*this->TxInSample;//pow(10.,-35./20.)
			}
			else{
				constexpr float A[3]={1,1.9952623149688795,3.9810717055349722};
								   //{1.,pow(10.,6./20.),pow(10.,12./20.)};
				this->RxSample=A[rprf&0x03]*s;
			}
		}
		
		void CLKTickIn(){
			this->resample_clk_div++;
			if (this->resample_clk_div>=12){
				this->resample_clk_div=0;
				this->ATxIFilterUpdate();
			}
		}
		
		void setSampleRate(unsigned long rate){
			this->RxBufferIndex=0;
			this->analog_dcd_timer=0;
			this->RxConvFilter75bpsSize=(2*rate)/(450-390);
			this->RxConvFilter1200bpsSize=(2*rate)/(2100-1300);
			
			if (this->RxBufferSamples!=NULL) free(RxBufferSamples);
			this->RxBufferSamples=(float*)malloc(this->RxConvFilter75bpsSize*sizeof(float));
			if (this->RxConvFilter75bps1!=NULL) free(this->RxConvFilter75bps1);
			this->RxConvFilter75bps1=(std::complex<double>*)malloc(this->RxConvFilter75bpsSize*sizeof(std::complex<double>));
			if (this->RxConvFilter75bps0!=NULL) free(this->RxConvFilter75bps0);
			this->RxConvFilter75bps0=(std::complex<double>*)malloc(this->RxConvFilter75bpsSize*sizeof(std::complex<double>));
			if (this->RxConvFilter1200bps1!=NULL) free(this->RxConvFilter1200bps1);
			this->RxConvFilter1200bps1=(std::complex<double>*)malloc(this->RxConvFilter1200bpsSize*sizeof(std::complex<double>));
			if (this->RxConvFilter1200bps0!=NULL) free(this->RxConvFilter1200bps0);
			this->RxConvFilter1200bps0=(std::complex<double>*)malloc(this->RxConvFilter1200bpsSize*sizeof(std::complex<double>));
			
			auto hamming=[](unsigned short x, unsigned short n){return 0.53836-0.46164*cos(2*M_PI*((double)x)/((double)(n-1)));};
			double A;
			this->RxConvFilter75bpsNorm=0;
			for (unsigned long i=0;i<this->RxConvFilter75bpsSize;i++){
				A=hamming(i,this->RxConvFilter75bpsSize);
				this->RxConvFilter75bpsNorm+=A;
				this->RxConvFilter75bps1[i]=A*exp(2i*M_PI*((double)390*i)/48000.);
				this->RxConvFilter75bps0[i]=A*exp(2i*M_PI*((double)450*i)/48000.);
			}
			this->RxConvFilter1200bpsNorm=0;
			for (unsigned long i=0;i<this->RxConvFilter1200bpsSize;i++){
				A=hamming(i,this->RxConvFilter1200bpsSize);
				this->RxConvFilter1200bpsNorm+=A;
				this->RxConvFilter1200bps1[i]=A*exp(2i*M_PI*((double)1300*i)/48000.);
				this->RxConvFilter1200bps0[i]=A*exp(2i*M_PI*((double)2100*i)/48000.);
			}
		}
		
		void generateTxInSample(unsigned long sampleRate){
			constexpr unsigned int LF=line_v23_75bps_1|line_v23_75bps_0|line_DTMF_697Hz|line_DTMF_770Hz|line_DTMF_852Hz|line_DTMF_941Hz;
			constexpr unsigned int HF=line_DTMF_1209Hz|line_v23_1200bps_1|line_DTMF_1336Hz|line_DTMF_1477Hz|line_DTMF_1633Hz|line_v23_1200bps_0;
			this->TxInSample=0;
			
			if ((bool)(this->Tx_din&LF)){
				switch (this->Tx_din&LF){
					case line_v23_75bps_1: this->fgen1_phase+=390./((float)sampleRate);break;
					case line_v23_75bps_0: this->fgen1_phase+=450./((float)sampleRate);break;
					case line_DTMF_697Hz: this->fgen1_phase+=697./((float)sampleRate);break;
					case line_DTMF_770Hz: this->fgen1_phase+=770./((float)sampleRate);break;
					case line_DTMF_852Hz: this->fgen1_phase+=852./((float)sampleRate);break;
					case line_DTMF_941Hz: this->fgen1_phase+=941./((float)sampleRate);break;
				}
				if (this->fgen1_phase>=1) this->fgen1_phase--;
				
				if ((bool)(this->Tx_din&(line_v23_75bps_1|line_v23_75bps_0))){
					TxInSample+=sin(2*M_PI*this->fgen1_phase);
				}
				else{
					TxInSample+=0.5011872336272722*sin(2*M_PI*this->fgen1_phase);//pow(10.,-6./20.)
				}
			}
			else this->fgen1_phase=0;
			if ((bool)(this->Tx_din&HF)){//DTMF HF+v23 1200Baud
				switch (this->Tx_din&HF){
					case line_DTMF_1209Hz: this->fgen2_phase+=1209./((float)sampleRate);break;
					case line_v23_1200bps_1: this->fgen2_phase+=1300./((float)sampleRate);break;
					case line_DTMF_1336Hz: this->fgen2_phase+=1336./((float)sampleRate);break;
					case line_DTMF_1477Hz: this->fgen2_phase+=1477./((float)sampleRate);break;
					case line_DTMF_1633Hz: this->fgen2_phase+=1633./((float)sampleRate);break;
					case line_v23_1200bps_0: this->fgen2_phase+=2100./((float)sampleRate);break;
				}
				if (this->fgen2_phase>=1) this->fgen2_phase--;
				
				if ((bool)(this->Tx_din&(line_v23_1200bps_1|line_v23_1200bps_0))){
					TxInSample+=sin(2*M_PI*this->fgen2_phase);
				}
				else{
					TxInSample+=0.6309573444801932*sin(2*M_PI*this->fgen2_phase);//pow(10.,-4./20.)
				}
			}
			else this->fgen2_phase=0;
		}
		
		void processRxInSample(unsigned long sampleRate){
			constexpr float N2[8]={0.0035481338923357532,0.0044668359215096305,0.005623413251903491,0.00707945784384138,0.008912509381337459,0.011220184543019636,0.01412537544622754,0.01778279410038923};
								//{pow(10.,-49./20.),pow(10.,-47./20.),pow(10.,-45./20.),pow(10.,-43./20.),pow(10.,-41./20.),pow(10.,-39./20.),pow(10.,-37./20.),pow(10.,-35./20.)};
			constexpr float N1r[2]={1.4125375446227544,1.4962356560944334};//{pow(10.,3./20.),pow(10.,3.5/20.)};
			unsigned char rprf=this->REG[this->RPRF].load(std::memory_order_relaxed);
			//v23 audio decoding
			if ((bool)(this->Rx_dout&line_analog)&&(rprf&0x03)!=0x03){
				this->RxBufferSamples[this->RxBufferIndex]=this->RxSample;
				
				bool channel=(bool)(this->REG[this->RPROG].load(std::memory_order_relaxed)&0x04);
				bool filter=!(bool)(rprf&0x04);
				bool carrier_delay=!(bool)(this->REG[this->RPRX].load(std::memory_order_relaxed)&0x01);
				if (filter){
					//filter not implemented as described in the TS7514 pdf / should give better error tolerance + simpler to implement
					std::complex<double> R1=0;
					std::complex<double> R0=0;
					
					double A;
					
					if (this->MCnBC_buf==channel){//1200bps -> update result at a rate of 4800Hz to be more efficient
						this->analog_rx_update_tick+=4800;
						if (this->analog_rx_update_tick>=sampleRate){
							this->analog_rx_update_tick-=sampleRate;
							
							if (this->RxBufferIndex<this->RxConvFilter1200bpsSize-1){
								unsigned long n=this->RxConvFilter1200bpsSize-1-this->RxBufferIndex;
								for (unsigned long i=0;i<n;i++){
									double v=this->RxBufferSamples[this->RxConvFilter75bpsSize+i-n];
									R1+=this->RxConvFilter1200bps1[i]*v;
									R0+=this->RxConvFilter1200bps0[i]*v;
								}
								for (unsigned long i=n;i<this->RxConvFilter1200bpsSize;i++){
									double v=this->RxBufferSamples[i-n];
									R1+=this->RxConvFilter1200bps1[i]*v;
									R0+=this->RxConvFilter1200bps0[i]*v;
								}
							}
							else{
								unsigned long p=this->RxBufferIndex-this->RxConvFilter1200bpsSize+1;
								for (unsigned long i=0;i<this->RxConvFilter1200bpsSize;i++){
									double v=this->RxBufferSamples[i+p];
									R1+=this->RxConvFilter1200bps1[i]*v;
									R0+=this->RxConvFilter1200bps0[i]*v;
								}
							}
							
							bool dcd=(bool)(this->Rx_din_analog&line_analog);
							A=sqrt(norm(R1)+norm(R0))/(this->RxConvFilter1200bpsNorm);
							
							if (dcd){
								if (A<N2[this->REG[this->RHDL].load(std::memory_order_relaxed)&0x07]){
									this->analog_dcd_timer++;
									if ((!carrier_delay)||this->analog_dcd_timer>=48){//10ms
										dcd=false;
										this->analog_dcd_timer=0;
									}
								}
								else this->analog_dcd_timer=0;
							}
							else{
								if (A>N2[this->REG[this->RHDL].load(std::memory_order_relaxed)&0x07]*N1r[(this->REG[this->RHDL].load(std::memory_order_relaxed)&0x08)>>3]){
									this->analog_dcd_timer++;
									if ((!carrier_delay)||this->analog_dcd_timer>=48){//10ms
										dcd=true;
										this->analog_dcd_timer=0;
									}
								}
								else this->analog_dcd_timer=0;
							}
							
							this->Rx_din_analog=(norm(R1)>norm(R0)?line_v23_1200bps_1:line_v23_1200bps_0);
							this->Rx_din_analog|=dcd?line_analog:0;
							this->updateRx();
						}
					}
					else{//75bps -> update result at a rate of 300Hz to be more efficient
						this->analog_rx_update_tick+=300;
						if (this->analog_rx_update_tick>=sampleRate){
							this->analog_rx_update_tick-=sampleRate;
							
							unsigned long n=this->RxConvFilter75bpsSize-this->RxBufferIndex-1;
							for (unsigned long i=0;i<n;i++){
								double v=this->RxBufferSamples[this->RxConvFilter75bpsSize-n+i];
								R1+=this->RxConvFilter75bps1[i]*v;
								R0+=this->RxConvFilter75bps0[i]*v;
							}
							for (unsigned long i=n;i<this->RxConvFilter75bpsSize;i++){
								double v=this->RxBufferSamples[i-n];
								R1+=this->RxConvFilter75bps1[i]*v;
								R0+=this->RxConvFilter75bps0[i]*v;
							}
							
							bool dcd=(bool)(this->Rx_din_analog&line_analog);
							A=sqrt(norm(R1)+norm(R0))/(this->RxConvFilter75bpsNorm);
						
							if (dcd){
								if (A<N2[this->REG[this->RHDL].load(std::memory_order_relaxed)&0x07]){
									this->analog_dcd_timer++;
									if ((!carrier_delay)||this->analog_dcd_timer>=6){//20ms
										dcd=false;
										this->analog_dcd_timer=0;
									}
								}
								else this->analog_dcd_timer=0;
							}
							else{
								if (A>N2[this->REG[this->RHDL].load(std::memory_order_relaxed)&0x07]*N1r[(this->REG[this->RHDL].load(std::memory_order_relaxed)&0x08)>>3]){
									this->analog_dcd_timer++;
									if ((!carrier_delay)||this->analog_dcd_timer>=6){//20ms
										dcd=true;
										this->analog_dcd_timer=0;
									}
								}
								else this->analog_dcd_timer=0;
							}
							
							this->Rx_din_analog=(norm(R1)>norm(R0)?line_v23_75bps_1:line_v23_75bps_0);
							this->Rx_din_analog|=dcd?line_analog:0;
							this->updateRx();
						}
					}
				}
				else{
					//rx / dcd data not computed -> garbage value
					//TODO
					this->Rx_din_analog=line_analog;
					this->analog_dcd_timer=0;
					this->updateRx();
				}
				
				this->RxBufferIndex++;
				if (this->RxBufferIndex>=this->RxConvFilter75bpsSize) this->RxBufferIndex=0;
				
			}
			else{
				this->Rx_din_analog=0;
				this->analog_dcd_timer=0;
			}
		}
		
	private:
		unsigned char input_register;
		bool MODEMnDTMF=true;
		bool MCnBC=true;
		bool MODEMnDTMF_buf=true;
		bool MCnBC_buf=true;
		bool nRTS=false;
		bool nRTS_buf=false;
		bool TxD=false;
		bool ATxI=false;
		
		unsigned short Tx_din;
		unsigned short Tx_dout;
		unsigned short Rx_dout;
		unsigned short Rx_din;
		
		unsigned int buzzer_clock_tick=0;
		
		float TxInSample=0;
		float fgen1_phase=0;
		float fgen2_phase=0;
		
		std::function<void(bool)> sendRxD=[](bool b){};
		std::function<void(bool)> sendWLO=[](bool b){};
		std::function<void(bool)> sendnDCD=[](bool b){};
		std::function<void(unsigned short)> sendATO=[](unsigned short b){};
		
		unsigned char resample_clk_div=0;
		float ATxI_mean_value=0;
		float ATxI_sample_out=0;
#if defined(__x86_64__) || defined(_M_X64)
		float ATxIFilterBufferXA[4] alignas(16);
		float ATxIFilterBufferB[4] alignas(16);
#else
		float ATxIFilterBuffer[6];
#endif
		unsigned short ATxITimeout=0;
		constexpr static unsigned short ATxITimeoutMax=24576;
		
		unsigned long RxConvFilter75bpsSize=0;
		unsigned long RxConvFilter1200bpsSize=0;
		double RxConvFilter75bpsNorm=1;
		double RxConvFilter1200bpsNorm=1;
		std::complex<double>* RxConvFilter75bps1=NULL;
		std::complex<double>* RxConvFilter75bps0=NULL;
		std::complex<double>* RxConvFilter1200bps1=NULL;
		std::complex<double>* RxConvFilter1200bps0=NULL;
		float* RxBufferSamples=NULL;
		unsigned long RxBufferIndex=0;
		
		float RxSample=0;
		unsigned short Rx_din_analog=0;
		unsigned long analog_dcd_timer=0;
		unsigned long analog_rx_update_tick=0;
		
		
		void ATxIFilterUpdate(){
			if ((this->REG[this->RPTF].load(std::memory_order_relaxed)&0x0C)==0x00&&(bool)this->ATxITimeout){//ATxI selected
				this->ATxITimeout--;
				if (!(bool)this->ATxITimeout){//if ATxI does not change for a long time (<0.02s) disable ATxI audio processing
					this->resetATxIFilter();
				}
				
#if defined(__x86_64__) || defined(_M_X64)//SIMD SSE1 only to be compatible with all x86_64 CPUs + the implementation seems optimal
				__m128 C1,C2,C3;
				if ((this->REG[this->RPTF].load(std::memory_order_relaxed)&0x0E)==0x02){//low pass filter selected
					//Chebyshev type II 6th order low pass filter (biquad filter transposed direct form 2, cutoff frequency: 6000Hz, sampling frequency: 1228800Hz, attenuation: 55dB)
					this->ATxIFilterBufferXA[0]=0.0017234474663048761*(this->ATxI?1:-1);
					C1=_mm_set_ps(-1.998991279436035,-1.9981181127959642,-1.9859959913572462,0);
					C2=_mm_set_ps(1.9921506528893136,1.975834493024344,1.9609169919559772,0);
					C3=_mm_set_ps(-0.9924574213033137,-0.9761889637026712,-0.9613383234530147,0);
				}
				else{
					//Chebyshev type II 6th order low pass filter (biquad filter transposed direct form 2, cutoff frequency: 22000Hz, sampling frequency: 1228800Hz, attenuation: 55dB)
					this->ATxIFilterBufferXA[0]=0.0016506006830212339*(this->ATxI?1:-1);
					C1=_mm_set_ps(-1.986454389602778,-1.9747974586511543,-1.8192473545858276,0);
					C2=_mm_set_ps(1.9685314457776844,1.9107679201003114,1.8598449760063778,0);
					C3=_mm_set_ps(-0.9726187727577423,-0.9153908270370111,-0.8652353024330538,0);
				}
				this->ATxIFilterBufferXA[1]+=this->ATxIFilterBufferXA[0];
				this->ATxIFilterBufferXA[2]+=this->ATxIFilterBufferXA[1];
				this->ATxIFilterBufferXA[3]+=this->ATxIFilterBufferXA[2];
				float y=this->ATxIFilterBufferXA[3];
				__m128 Y=_mm_load_ps(this->ATxIFilterBufferXA);//Y=XA[1:4]
				__m128 X=_mm_shuffle_ps(Y,Y,(3<<0)|(0<<2)|(1<<4)|(2<<6));//X=XA[0:3]
				__m128 B=_mm_load_ps(this->ATxIFilterBufferB);
				_mm_store_ps(this->ATxIFilterBufferXA,_mm_add_ps(B,_mm_add_ps(_mm_mul_ps(C1,X),_mm_mul_ps(C2,Y))));//A=B+C1*X+C2*Y
				_mm_store_ps(this->ATxIFilterBufferB,_mm_add_ps(X,_mm_mul_ps(C3,Y)));//B=X+C3*Y
#else
				float x,y;
				if ((this->REG[this->RPTF].load(std::memory_order_relaxed)&0x0E)==0x02){//low pass filter selected
					//Chebyshev type II 6th order low pass filter (biquad filter transposed direct form 2, cutoff frequency: 6000Hz, sampling frequency: 1228800Hz, attenuation: 55dB)
					x=0.0017234474663048761*(this->ATxI?1:-1);
					
					y=x+this->ATxIFilterBuffer[0];
					this->ATxIFilterBuffer[0]=this->ATxIFilterBuffer[1]-1.9859959913572462*x+1.9609169919559772*y;
					this->ATxIFilterBuffer[1]=x-0.9613383234530147*y;
					
					x=y+this->ATxIFilterBuffer[2];
					this->ATxIFilterBuffer[2]=this->ATxIFilterBuffer[3]-1.9981181127959642*y+1.975834493024344*x;
					this->ATxIFilterBuffer[3]=y-0.9761889637026712*x;
					
					y=x+this->ATxIFilterBuffer[4];
					this->ATxIFilterBuffer[4]=this->ATxIFilterBuffer[5]-1.998991279436035*x+1.9921506528893136*y;
					this->ATxIFilterBuffer[5]=x-0.9924574213033137*y;
				}
				else{
					//Chebyshev type II 6th order low pass filter (biquad filter transposed direct form 2, cutoff frequency: 22000Hz, sampling frequency: 1228800Hz, attenuation: 55dB)
					x=0.0016506006830212339*(this->ATxI?1:-1);
					
					y=x+this->ATxIFilterBuffer[0];
					this->ATxIFilterBuffer[0]=this->ATxIFilterBuffer[1]-1.8192473545858276*x+1.8598449760063778*y;
					this->ATxIFilterBuffer[1]=x-0.8652353024330538*y;
					
					x=y+this->ATxIFilterBuffer[2];
					this->ATxIFilterBuffer[2]=this->ATxIFilterBuffer[3]-1.9747974586511543*y+1.9107679201003114*x;
					this->ATxIFilterBuffer[3]=y-0.9153908270370111*x;
					
					y=x+this->ATxIFilterBuffer[4];
					this->ATxIFilterBuffer[4]=this->ATxIFilterBuffer[5]-1.986454389602778*x+1.9685314457776844*y;
					this->ATxIFilterBuffer[5]=x-0.9726187727577423*y;
				}
	
#endif
				//simple exponential smoothing to remove signal <300Hz / constant
				float alpha=(this->REG[this->RPTF].load(std::memory_order_relaxed)==0x03)?250./1228800.:50./1228800.;//alpha=1-exp(-dt/tau) ~ dt/tau (exponential smoothing)
				this->ATxI_sample_out=y-this->ATxI_mean_value;
				this->ATxI_mean_value+=alpha*this->ATxI_sample_out;
			}
		}
		
		void writeRegister(){
			unsigned char n_reg=(this->input_register>>4)&0x07;
			unsigned char rprog=this->REG[this->RPROG].load(std::memory_order_relaxed);
			bool cmd_ok=(((rprog&3)==0)||
						 ((rprog&3)==3)||
						 ((rprog&3)==1&&(this->input_register&0x80)==0)||
						 ((rprog&3)==2&&(this->input_register&0x80)==0x80)
						)&&((rprog&0x08)==0);
			//printf("TS7514 CMD 0x%02X ",this->input_register);
			if (n_reg==this->RPROG||cmd_ok){
				switch (n_reg){
					case RPTF:
						if ((!(bool)(this->input_register&0x0C))&&((bool)(this->REG[this->RPTF].load(std::memory_order_relaxed)&0x0C))){//try to avoid poping when selecting ATxI
							this->resetATxIFilter();
						}
						break;
				}
				this->REG[n_reg].store(this->input_register&0x0F,std::memory_order_relaxed);
				//printf("OK\n");
				this->updateTx();
				this->updateRx();
				this->debug_cmd(this->input_register);
				
			}
			/*else{
				printf("NOK\n");
			}*/
		}
		
		void resetATxIFilter(){
			this->ATxI_sample_out=0;
			this->ATxI_mean_value=0;
#if defined(__x86_64__) || defined(_M_X64)
			memset(&(this->ATxIFilterBufferXA),0x00,sizeof(this->ATxIFilterBufferXA));
			memset(&(this->ATxIFilterBufferB),0x00,sizeof(this->ATxIFilterBufferB));
#else
			memset(&(this->ATxIFilterBuffer),0x00,sizeof(this->ATxIFilterBuffer));
#endif
		}
		
		void updateTx(){
			unsigned short nTx_d=0;
			if (!this->nRTS_buf){
				if (this->MODEMnDTMF_buf){
					if (this->REG[this->RPTF].load(std::memory_order_relaxed)!=0){
						nTx_d=0;
					}
					else if (this->MCnBC_buf){
						nTx_d=this->TxD?line_v23_1200bps_1:line_v23_1200bps_0;
					}
					else{
						nTx_d=this->TxD?line_v23_75bps_1:line_v23_75bps_0;
					}
				}
				else{
					nTx_d=0;
					unsigned char rptf=this->REG[this->RPTF].load(std::memory_order_relaxed);
					unsigned char rdtmf=this->REG[this->RDTMF].load(std::memory_order_relaxed);
					const unsigned short lf[4]={line_DTMF_697Hz,line_DTMF_770Hz,line_DTMF_852Hz,line_DTMF_941Hz};
					const unsigned short hf[4]={line_DTMF_1209Hz,line_DTMF_1336Hz,line_DTMF_1477Hz,line_DTMF_1633Hz};
					if (rptf==0||rptf==0x08) nTx_d|=lf[rdtmf&0x03];
					if (rptf==0||rptf==0x04) nTx_d|=hf[rdtmf>>2];
				}
			}
			if (this->Tx_din!=nTx_d){
				this->Tx_din=nTx_d;
				this->updateRx();
				//////////////////////////////
			}
			unsigned char rate=this->REG[this->RATE].load(std::memory_order_relaxed);
			if ((rate==0x0E||rate==0x0F)&&this->Tx_dout!=0){
				this->Tx_dout=0;
				this->sendATO(this->Tx_dout);
			}
			else if (this->Tx_dout!=this->Tx_din){
				this->Tx_dout=this->Tx_din;
				this->sendATO(this->Tx_dout);
			}
		}
		
		void updateRx(){
			bool channel=(bool)(this->REG[this->RPROG].load(std::memory_order_relaxed)&0x04);
			unsigned char rprf=this->REG[this->RPRF].load(std::memory_order_relaxed);
			unsigned short rx=0;
			if ((rprf&0x03)==0x03){
				rx=this->Tx_din;
			}
			else{
				rx=this->Rx_dout;
			}
			bool dcd;
			const unsigned short MC_filter=line_DTMF_1209Hz|line_v23_1200bps_1|line_DTMF_1336Hz|line_DTMF_1477Hz|line_DTMF_1633Hz|line_v23_1200bps_0;//1kHz-2.5kHz
			const unsigned short BC_filter=line_v23_75bps_1|line_call_progress_tone|line_v23_75bps_0;//wide: 300Hz-600Hz / narrow: 350Hz-500Hz
			if ((bool)(rx&line_analog)){
				rx=this->Rx_din_analog&(MC_filter|BC_filter);
				dcd=(bool)(this->Rx_din_analog&line_analog);
			}
			else{
				//unsigned char rprx=this->REG[this->RPRX].load(std::memory_order_relaxed);
				if (!(bool)(rprf&0x04)){
					rx&=(this->MCnBC_buf==channel)?MC_filter:BC_filter;
				}
				dcd=(bool)(rx&~(line_analog|line_Closed));
			}
			if (this->Rx_din!=rx){
				//printf("Rx %04X / MCnBC %i\n",rx,this->MCnBC_buf);
				this->Rx_din=rx;
				this->sendnDCD(!dcd);
				this->sendRxD((bool)(rx&(line_v23_75bps_1|line_v23_1200bps_1)));
				//ZCO not implemented
			}
		}
	
};
#endif