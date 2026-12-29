#ifndef MINITEL_NETWORK_MODULES_H
#define MINITEL_NETWORK_MODULES_H

#include "circuit/DIN5/MinitelNetwork.h"
#include "imgui.h"
#include "io/NotificationServer.h"
#include "GLFW/glfw3.h"
#include "cJSON/cJSON.h"
#include <cstdio>
#include <queue>
#include <mutex>
#include <atomic>
#include <ixwebsocket/IXWebSocket.h>
#include "circuit/DIN5/vdt.h"
#include "encoding.h"
#include "desktop/thread_affinity.h"
#include <filesystem>
#include <ctime>
#include "desktop/data_path.h"

class SimplifiedMinitelNetworkAppAutoStart: public SimplifiedMinitelNetworkApp{
	public:
		virtual void PWRCallback(bool b) override final{
			if (this->PWR&&!b) this->PTout=true;
			this->PWR=b;
		}
		
		virtual void PTCallback(bool b) override final{
			this->PTin=b;
		}
		
		virtual void RxCallback(unsigned char d) override final{
			constexpr unsigned short P=0b0110100110010110;
			d=((bool)(((P>>(d&0x0F))^(P>>(d>>4)))&0x01))?0x1A:d&0x7F;
			
			if (!this->vdts.updateSequence(d)) return;
			
			if (this->PTout){
				if (this->autoStart.load(std::memory_order_relaxed)&&this->isStandbyEvent()&&this->PTin==true){
					this->PTout=false;
					this->TxBuffer.push(0x1B);
					this->TxBuffer.push(0xBB);
					this->TxBuffer.push(0x6A);
					this->TxBuffer.push(0xD8);
					this->TxBuffer.push(0x41);
				}
			}
			else{
				
			}
		}
		
		virtual bool TxEmpty() override final{
			return this->TxBuffer.empty();
		}
		
		virtual unsigned char TxPop() override final{
			unsigned char d=this->TxBuffer.front();
			constexpr unsigned short P=0b0110100110010110;
			d^=((P>>(d&0x0F))^(P>>(d>>4)))<<7;
			this->TxBuffer.pop();
			return d;
		}
		
		virtual void TxQueueEmptyCallback() final override{
			if (this->TxEmpty()) this->stop_delay_cnt=this->stop_delay_50ms;
		}
	
		virtual void CLKCallback() final override{
			if ((bool)this->stop_delay_cnt){
				this->stop_delay_cnt--;
				if (!(bool)this->stop_delay_cnt){
					this->PTout=true;
				}
			}
		}
	protected:
		std::atomic_bool autoStart=false;
	private:
		bool PTin=false;
		bool PWR=false;
		VideotexSplitter vdts;
		
		std::queue<unsigned char> TxBuffer;
		
		constexpr static unsigned short stop_delay_50ms=480;
		unsigned short stop_delay_cnt=0;
		
		bool isStandbyEvent(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::SEP&&this->vdts.sequence.back()==0x72;}
		
};

class AutoStartModule: public SimplifiedMinitelNetworkAppAutoStart{
	public:
		void widget(){
			bool auto_start=this->autoStart.load(std::memory_order_relaxed);
			ImGui::Checkbox("Allumer le minitel au lancement de l'émulation",&(auto_start));
			this->autoStart.store(auto_start,std::memory_order_relaxed);
		}
		
		void importConfig(cJSON* config){
			config=cJSON_GetObjectItemCaseSensitive(config,"auto start");
			if (cJSON_IsBool(config)){
				this->autoStart.store(cJSON_IsTrue(config),std::memory_order_relaxed);
			}
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddBoolToObject(config,"auto start",this->autoStart.load(std::memory_order_relaxed));
		}
};



class SimplifiedMinitelNetworkAppPrinter: public SimplifiedMinitelNetworkApp{
	public:
		~SimplifiedMinitelNetworkAppPrinter(){
			char* data=this->printedData.exchange(NULL,std::memory_order_relaxed);
			if (data!=NULL) free(data);
		}
		
		virtual void PWRCallback(bool b) override final{
			if (this->PWR&&!b) this->PTout=true;
			this->PWR=b;
		}
		
		virtual void PTCallback(bool b) override final{
			this->PTin=b;
		}
		virtual void RxCallback(unsigned char d) override final{
			constexpr unsigned short P=0b0110100110010110;
			d=((bool)(((P>>(d&0x0F))^(P>>(d>>4)))&0x01))?0x1A:d&0x7F;
			
			if (!this->vdts.updateSequence(d)) return;
			
			if (this->PTout){
				if (this->activated.load(std::memory_order_relaxed)&&this->isDCPrinterCMD()){
					this->PTout=false;
					this->TxBuffer.push(0x1B);
					this->TxBuffer.push(0x21);
					this->TxBuffer.push(0x39);
				}
			}
			else{
				if (this->isPrintCMD()){
					this->printPage();
				}
				else if (this->isILCPrinterCMD()||this->isCDGCMD()){
					this->PTout=true;
				}
				else if (this->vdts.getSequenceType()==VideotexSplitter::SequenceType::OTHER){
					if (d==0x0C) this->PrintBuffer.clear();
					else{
						if (this->PrintBuffer.size()>=2&&d==0x0A&&this->PrintBuffer[this->PrintBuffer.size()-1]==0x0D&&this->PrintBuffer[this->PrintBuffer.size()-2]==0x08){//BS CR LF -> CR LF
							this->PrintBuffer.erase(this->PrintBuffer.end()-2);
						}
						if (this->fr.load(std::memory_order_relaxed)) this->printISO646FRChar(d);
						else this->printASCIIChar(d);
					}
				}
				
			}
		}
		
		virtual bool TxEmpty() override final{
			return this->TxBuffer.empty();
		}
		
		virtual unsigned char TxPop() override final{
			unsigned char d=this->TxBuffer.front();
			constexpr unsigned short P=0b0110100110010110;
			d^=((P>>(d&0x0F))^(P>>(d>>4)))<<7;
			this->TxBuffer.pop();
			return d;
		}
	protected:
		std::atomic_bool fr=true;//ASCII or ISO/CEI 646 FR
		std::atomic_bool activated=true;
		std::atomic<char*> printedData=NULL;
	private:
		bool PTin=false;
		bool PWR=false;
		VideotexSplitter vdts;
		
		std::vector<unsigned char> PrintBuffer;
		std::queue<unsigned char> TxBuffer;
		
		bool isDCPrinterCMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_nF&&this->vdts.sequence[1]==0x21&&this->vdts.sequence[2]==0x38;}
		bool isPrintCMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_Fp_DA&&this->vdts.sequence[1]==0x35&&this->vdts.sequence[2]==0x40;}
		bool isILCPrinterCMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_nF&&this->vdts.sequence[1]==0x21&&this->vdts.sequence[2]==0x3A;}
		bool isCDGCMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_nF&&this->vdts.sequence.back()==0x3C&&this->vdts.sequence[1]==0x22;}
		
		void printPage(){
			this->PrintBuffer.push_back(0);
			char* data=(char*)malloc(this->PrintBuffer.size()*sizeof(char));
			strcpy(data,(const char*)this->PrintBuffer.data());
			data=this->printedData.exchange(data,std::memory_order_release);
			if (data!=NULL) free(data);
		}
		
		void printASCIIChar(unsigned char c){
			this->PrintBuffer.push_back(c);//7bit ASCII is compatible with UTF-8
		}
		
		void printISO646FRChar(unsigned char c){
			switch (c){
				case 0x23:
					this->PrintBuffer.push_back(0xC2);
					this->PrintBuffer.push_back(0xA3);
					break;
				case 0x27:
					this->PrintBuffer.push_back(0xE2);
					this->PrintBuffer.push_back(0x80);
					this->PrintBuffer.push_back(0x99);
					break;
				case 0x40:
					this->PrintBuffer.push_back(0xC3);
					this->PrintBuffer.push_back(0xA0);
					break;
				case 0x5B:
					this->PrintBuffer.push_back(0xC2);
					this->PrintBuffer.push_back(0xB0);
					break;
				case 0x5C:
					this->PrintBuffer.push_back(0xC3);
					this->PrintBuffer.push_back(0xA7);
					break;
				case 0x5D:
					this->PrintBuffer.push_back(0xC2);
					this->PrintBuffer.push_back(0xA7);
					break;
				case 0x60:
					this->PrintBuffer.push_back(0xC2);
					this->PrintBuffer.push_back(0xB5);
					break;
				case 0x7B:
					this->PrintBuffer.push_back(0xC3);
					this->PrintBuffer.push_back(0xA9);
					break;
				case 0x7C:
					this->PrintBuffer.push_back(0xC3);
					this->PrintBuffer.push_back(0xB9);
					break;
				case 0x7D:
					this->PrintBuffer.push_back(0xC3);
					this->PrintBuffer.push_back(0xA8);
					break;
				case 0x7E:
					this->PrintBuffer.push_back(0xC2);
					this->PrintBuffer.push_back(0xA8);
					break;
				default:this->PrintBuffer.push_back(c);break;
			}
		}
		
};

class PrinterModule: public SimplifiedMinitelNetworkAppPrinter{
	public:
		~PrinterModule(){
			if (this->last_print!=NULL) free(this->last_print);
		}
		void window(){
				char* data=this->printedData.exchange(NULL,std::memory_order_relaxed);
				if (data!=NULL){
					free(this->last_print);
					this->last_print=data;
					this->show=true;
				}
				if (this->last_print==NULL){
					this->show=false;
					return;
				}
				if (!this->show) return;
				
				ImGui::SetNextWindowSizeConstraints(ImVec2(-1,-1),ImVec2(-1,-1));
				ImGui::Begin("Imprimante",&(this->show),ImGuiWindowFlags_AlwaysAutoResize);
				ImGui::Text("%s",this->last_print);
				constexpr char btxt[]="Copier dans le presse-papier";
				int min_size=ImGui::CalcTextSize(btxt).x+2*ImGui::GetStyle().FramePadding.x;
				int w_size=ImGui::CalcTextSize(this->last_print).x;
				if(ImGui::Button(btxt,ImVec2(w_size>min_size?w_size:min_size,0))){
					glfwSetClipboardString(NULL,this->last_print);
					getNotificationServer()->notify("Texte copié dans le presse-papier",ImVec4(0,1,1,1));
				}
				ImGui::End();
		}
		void widget(){
			if (ImGui::TreeNode("Imprimante Vidéotex")){
				
				bool printer_activated=this->activated.load(std::memory_order_relaxed);
				if (ImGui::Checkbox("Imprimante activée",&printer_activated)) this->activated.store(printer_activated,std::memory_order_relaxed);
				
				if (printer_activated){
					ImGui::Text("Impression: Fnct+I F (français) / Fnct+I A (anglais)");
					
					int lang = this->fr.load(std::memory_order_relaxed)?1:0;
					ImGui::Text("Langue de l'imprimante:");
					ImGui::Indent();
					ImGui::RadioButton("français", &lang, 1);
					ImGui::SameLine();
					ImGui::RadioButton("anglais", &lang, 0);
					ImGui::Unindent();
					this->fr.store((bool)lang,std::memory_order_relaxed);
					
					ImGui::TextDisabled("L'imprimante ne prends pas en charge les charactères semi-graphiques et le DRCS.");
					ImGui::TextDisabled("Pour que l'impression marche:");
					ImGui::Indent();
					ImGui::TextDisabled("Le minitel doit être en standard Vidéotex ou mixte.");
					ImGui::TextDisabled("La prise périinformatique doit être libre et non hinibée.");
					ImGui::Unindent();
				}
				
				if (this->last_print!=NULL) ImGui::Checkbox("Afficher la dernière impression",&(this->show));
				
				ImGui::TreePop();
			}
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"enabled");
			if (cJSON_IsBool(c_param)){
				this->activated.store(cJSON_IsTrue(c_param),std::memory_order_relaxed);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"fr");
			if (cJSON_IsBool(c_param)){
				this->fr.store(cJSON_IsTrue(c_param),std::memory_order_relaxed);
			}
		}
		
		void exportConfig(cJSON* config){
			cJSON_AddBoolToObject(config,"enabled",this->activated.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"fr",this->fr.load(std::memory_order_relaxed));
		}
	private:
		char* last_print=NULL;
		bool show=false;
};

class SimplifiedMinitelNetworkAppWebsocket: public SimplifiedMinitelNetworkApp{//TODO: rewrite
	public:
		virtual void PWRCallback(bool b) final override{
			if (this->PWR&&!b){
				this->forceReset();
			}
			this->PWR=b;
		};
		virtual void PTCallback(bool b) override final{
			this->PTin=b;
		}
		virtual void RxCallback(unsigned char d) override final{
			constexpr unsigned short P=0b0110100110010110;
			
			if (this->currentState==CONNECTED) CONNECTEDReceivePassthrough(d);
			
			if (!this->vdts.updateSequence(((bool)(((P>>(d&0x0F))^(P>>(d>>4)))&0x01))?0x1A:d&0x7F)) return;
			
			switch (this->currentState){
				case RESTING:
					this->RESTINGReceiveCMD();
					break;
				case INIT_MODULE:
					this->INIT_MODULEReceiveCMD();
					break;
				case PARAMETERS:
					this->PARAMETERSReceiveCMD();
					break;
				case CONFIGURE:
					this->CONFIGUREReceiveCMD();
					break;
				case CONNECTED:
					this->CONNECTEDReceiveCMD();
					break;
				case UNINIT_MODULE:
					this->UNINIT_MODULEReceiveCMD();
					break;
			}
			
			this->lastSEP49=this->isSEP49CMD();
		}
		
		virtual void TxQueueEmptyCallback() override final{
			switch (this->currentState){
				case UNINIT_MODULE:this->UNINIT_MODULETxQueueEmpty();break;
				default:break;
			}
		}
		
		virtual bool TxEmpty() override final{
			std::lock_guard<std::mutex> lock(this->pMQMutex);
			return this->qTx.empty();
		}
		virtual unsigned char TxPop() override final{
			std::lock_guard<std::mutex> lock(this->pMQMutex);
			unsigned char d=this->qTx.front();
			this->logVDT(d);
			constexpr unsigned short P=0b0110100110010110;
			d^=((P>>(d&0x0F))^(P>>(d>>4)))<<7;
			this->qTx.pop();
			return d;
		}
		virtual void RxWaitCallback() final override{
			switch (this->currentState){
				case CONNECTED:this->CONNECTEDRxWait();break;
				default:break;
			}
		};
		
		virtual void CLKCallback() final override{
			if (this->currentState==this->CONNECTED) this->CONNECTEDPollCMD();
			if (this->currentState==this->UNINIT_MODULE) this->UNINIT_MODULEPollCMD();
		}
		
		~SimplifiedMinitelNetworkAppWebsocket(){
			this->disconnect();
		}
		
		void setURL(const char* url){
			std::vector<unsigned char>* p=utf8_to_videotex_ts9347(url,false,true);
			
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			this->parameters.wsBuffer.clear();
			this->parameters.wsSplit.clear();
			if (p->size()>0){
				this->parameters.wsBuffer.insert(this->parameters.wsBuffer.end(), p->begin(), p->end());
				//compute the length of each visible characters
				size_t i=0;
				int n=0;
				while (i<p->size()){
					switch ((*p)[i]){
						case 0x0E:
						case 0x0F:
							n++;
							i++;
							break;
						case 0x19://p is considered a valid videotex data
							if (((*p)[i+1]&0xF0)==0x40){
								i+=3;
								n+=3;
							}
							else{
								i+=2;
								n+=2;
							}
							this->parameters.wsSplit.push_back(n);
							n=0;
							break;
						default:
							n++;
							i++;
							this->parameters.wsSplit.push_back(n);
							n=0;
							break;
					}
				}
				this->parameters.wsSplit[this->parameters.wsSplit.size()-1]+=n;//if SI/SO at the end of the videotex data
			}
			delete p;
			if (this->currentState==this->PARAMETERS){
				lock.unlock();
				this->refreshURLLine(this->parameters.currentLine==0);
			}
		}
		
		char* getURL(){
			std::lock_guard<std::mutex> lock(this->parameters.wsMutex);
			char* d=videotex_to_utf8(&(this->parameters.wsBuffer));
			return d;
		}
	protected:
		struct {
			std::vector<unsigned char> wsBuffer;
			std::vector<unsigned char> wsSplit;
			std::mutex wsMutex;
			
			std::atomic<unsigned char> baudrate=3;
			std::atomic_bool parity=false;
			std::atomic<unsigned char> ping=3;
			
			std::atomic<unsigned char> display=0;
			std::atomic_bool echo=false;
			std::atomic_bool extendedKeyboard=false;
			std::atomic_bool upperCase=false;
			std::atomic_bool cursor=false;
			
			std::atomic_bool vdt=false;
			
			unsigned char currentLine=0;
		} parameters;
		
		enum State{
			RESTING,
			INIT_MODULE,
			PARAMETERS,
			CONFIGURE,
			CONNECTED,
			UNINIT_MODULE
		};
		enum State currentState=this->RESTING;
	private:
		bool PTin=false;
		
		ix::WebSocket webSocket;
		std::mutex pMQMutex;
		std::queue<unsigned char> qTx;
		std::vector<unsigned char> qRx;
		bool lastSEP49=false;
		VideotexSplitter vdts;
		unsigned char subState=0;
		bool PWR=false;
		
		FILE* VDTFile=NULL;
		
		void forceReset(){
			std::queue<unsigned char> empty;
			std::swap(this->qTx,empty);
			this->qRx.clear();
			this->vdts.reset();
			this->subState=0;
			this->currentState=this->RESTING;
			this->disconnect();
			this->PTout=true;
			this->saveVDT();
		}
		
		void addCharWsBuffer(){
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			if (this->parameters.wsSplit.size()==29*2){
				lock.unlock();
				this->print(bell,sizeof(bell)/sizeof(bell[0]));
			}
			else{
				for (unsigned char d: this->vdts.sequence){
					this->qTx.push(d);
					this->parameters.wsBuffer.push_back(d);
				}
				this->parameters.wsSplit.push_back(this->vdts.sequence.size());
				if (this->parameters.wsSplit.size()==29){
					lock.unlock();
					this->moveCursor(4,12);
				}
			}
		}
		
		void removeCharWsBuffer(){
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			if (this->parameters.wsSplit.size()==0){
				lock.unlock();
				this->print(bell,sizeof(bell)/sizeof(bell[0]));
			}
			else{
				unsigned char l=this->parameters.wsSplit.back();
				this->parameters.wsSplit.pop_back();
				for (int i=0;i<l;i++) this->parameters.wsBuffer.pop_back();
				if (this->parameters.wsSplit.size()<2*29){
					if (this->parameters.wsSplit.size()==28){
						lock.unlock();
						this->moveCursor(3,40);
					}
					else{
						lock.unlock();
						this->qTx.push(0x08);
					}
					this->selectLineStatic(false);
					this->printString(".");
					this->qTx.push(0x08);
					this->selectLineStatic(true);
				}
			}
		}
		
		void deleteWsBuffer(){
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			if (this->parameters.wsSplit.size()==0){
				lock.unlock();
				this->print(bell,sizeof(bell)/sizeof(bell[0]));
			}
			else{
				this->parameters.wsBuffer.clear();
				this->parameters.wsSplit.clear();
				lock.unlock();
				this->refreshURLLine(this->parameters.currentLine==0);
			}
		}
		
		bool isSEP49CMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::SEP&&this->vdts.sequence[1]==0x49;}
		bool isModuleWakeCMD(){return this->lastSEP49&&this->vdts.getSequenceType()==VideotexSplitter::SequenceType::OTHER&&this->vdts.sequence[0]==0x57;}
		bool isModuleForceRestCMD(){return this->lastSEP49&&this->isSEP49CMD();}
		bool isModuleRestCMD(){return this->isSEP49CMD();}
		bool isACKCMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::SEP;}
		bool isPRO1CMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_Fp_PRO1;}
		bool isPRO2CMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_Fp_PRO2;}
		bool isPRO3CMD(){return this->vdts.getSequenceType()==VideotexSplitter::SequenceType::ESC_Fp_PRO3;}
		
		void RESTINGReceiveCMD(){
			if (this->PTin){
				if (this->isModuleWakeCMD()) this->INIT_MODULESendCMD();
			}
		}
		
		void INIT_MODULESendCMD(){
			if (this->currentState!=this->INIT_MODULE){
				this->subState=0;
				this->currentState=this->INIT_MODULE;
			}
			switch (this->subState){
				case 0:this->PTout=false;break;
				case 1:this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x6B);this->qTx.push(0x7F);break;
			}
		}
		
		void INIT_MODULEReceiveCMD(){
			switch (this->subState){
				case 0:
					if (this->isACKCMD()&&this->vdts.sequence.back()==0x54){
						this->subState=1;
						this->INIT_MODULESendCMD();
					}
					break;
				case 1:
					if (this->isPRO2CMD()&&this->vdts.sequence[2]==0x75){
						this->PARAMETERSSendCMD();
					}
					break;
			}
		}
		
		void PARAMETERSSendCMD(){
			this->currentState=this->PARAMETERS;
			this->printParametersStaticPage();
			{
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			if (this->parameters.wsSplit.size()==0){
				lock.unlock();
				this->setURL((char*)"ws://localhost:8080");
			}
			}
			this->changeSelection(this->parameters.currentLine);
		}
		
		void PARAMETERSReceiveCMD(){
			if (this->isModuleRestCMD()){
				this->UNINIT_MODULESendCMD();
			}
			else{
				switch(this->vdts.getSequenceType()){
					case VideotexSplitter::SequenceType::SEP://isACKCMD
						switch (this->vdts.sequence[1]){
							case 0x41://envoi
							{
								char* url=this->getURL();
								printf("WS: url=%s\n",url);
								free(url);
								this->createVDT();
								this->CONFIGURESendCMD();
								break;
							}
							case 0x48://suite
								this->changeSelection(this->parameters.currentLine+1);
								break;
							case 0x42://retour
								this->changeSelection(this->parameters.currentLine-1);
								break;
							case 0x45://annulation
								if (this->parameters.currentLine!=0) this->print(bell,sizeof(bell)/sizeof(bell[0]));
								else{
									this->deleteWsBuffer();
								}
								break;
							case 0x47://correction
								if (this->parameters.currentLine!=0) this->print(bell,sizeof(bell)/sizeof(bell[0]));
								else{
									this->removeCharWsBuffer();
								}
								break;
							case 0x43:
							case 0x44:
							case 0x46:
								this->print(bell,sizeof(bell)/sizeof(bell[0]));
								break;
							case 0x53:
							case 0x5B://re disable local echo
								this->print(disable_local_echo,sizeof(disable_local_echo)/sizeof(disable_local_echo[0]));
								break;
						}
						break;
					case VideotexSplitter::SequenceType::OTHER:
						if (this->parameters.currentLine!=0){
							if (this->vdts.sequence.size()==1&&this->vdts.sequence[0]==0x20) this->cycleParameterOption(this->parameters.currentLine);
							else this->print(bell,sizeof(bell)/sizeof(bell[0]));
						}
						else{
							if (this->vdts.sequence[0]>=0x20&&this->vdts.sequence[0]<=0x7E) this->addCharWsBuffer();
							else this->print(bell,sizeof(bell)/sizeof(bell[0]));
						}
						break;
					case VideotexSplitter::SequenceType::SS2://isSS2
						if (this->parameters.currentLine==0) this->addCharWsBuffer();
						else this->print(bell,sizeof(bell)/sizeof(bell[0]));
						this->vdts.sequence.clear();
						break;
					default:
						break;
				}
			}
		}
		
		void UNINIT_MODULESendCMD(){
			if (this->currentState!=this->UNINIT_MODULE){
				this->subState=0;
				this->currentState=this->UNINIT_MODULE;
			}
			switch (this->subState){
				case 0:this->print(reset_minitel,sizeof(reset_minitel)/sizeof(reset_minitel[0]));break;
				case 1:this->print(clear_bulk,sizeof(clear_bulk)/sizeof(clear_bulk[0]));break;
			}
			
		}
		
		void UNINIT_MODULEReceiveCMD(){
			if(this->subState==0){
				if (this->isACKCMD()&&this->vdts.sequence[1]==0x5E){
					this->subState=1;
					this->UNINIT_MODULESendCMD();
				}
			}
		}
		
		void UNINIT_MODULETxQueueEmpty(){
			if(this->subState==1){
				this->stop_delay_cnt=0;
				this->subState=2;
			}
		}
		
		constexpr static unsigned short stop_delay_50ms=480;
		unsigned short stop_delay_cnt=0;
		void UNINIT_MODULEPollCMD(){//wait 50ms as described in the STURM / not waiting could stop clear cmd in the middle of the screen + directory screen could be glitched (for the M12 we emulate)
			if (this->subState==2){
				this->stop_delay_cnt++;
				if (this->stop_delay_cnt>=this->stop_delay_50ms){
					this->PTout=true;
					this->currentState=this->RESTING;
					this->subState=0;
					this->saveVDT();
				}
			}
		}
		
		void CONFIGURESendCMD(){
			if (this->currentState!=this->CONFIGURE){
				this->subState=0;
				this->currentState=this->CONFIGURE;
			}
			switch(this->subState){
				case 0://modem status
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x62);this->qTx.push(0x5A);break;
				case 1://disable link keyboard->modem
					this->print(disable_local_echo,sizeof(disable_local_echo)/sizeof(disable_local_echo[0]));break;
				case 2://enable link keyboard->modem
					this->print(enable_local_echo,sizeof(enable_local_echo)/sizeof(enable_local_echo[0]));break;
				case 3://status
				case 9:
					this->qTx.push(0x1B);this->qTx.push(0x39);this->qTx.push(0x72);break;
				case 4://videotex standard
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x32);this->qTx.push(0x7E);break;
				case 5://tele standard
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x32);this->qTx.push(0x7D);break;
				case 6://keyboard status
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x72);this->qTx.push(0x59);break;
				case 7://simple keyboard
					this->qTx.push(0x1B);this->qTx.push(0x3B);this->qTx.push(0x6A);this->qTx.push(0x59);this->qTx.push(0x41);break;
				case 8://extended keyboard
					this->qTx.push(0x1B);this->qTx.push(0x3B);this->qTx.push(0x69);this->qTx.push(0x59);this->qTx.push(0x41);break;
				case 10://page
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x6A);this->qTx.push(0x43);break;
				case 11://roll
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x69);this->qTx.push(0x43);break;
				case 12://lower case
					this->print(default_lower_case,sizeof(default_lower_case)/sizeof(default_lower_case[0]));break;
				case 13://upper case
					this->print(default_upper_case,sizeof(default_upper_case)/sizeof(default_upper_case[0]));break;
				case 14://baudrate
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x6B);
					switch (this->parameters.baudrate.load(std::memory_order_relaxed)){
						case 0:this->qTx.push(0x52);break;
						case 1:this->qTx.push(0x64);break;
						case 2:this->qTx.push(0x76);break;
						case 3:this->qTx.push(0x7F);break;
					}
					break;
				case 15://disable cursor+clear screen+change state
					if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&1)){
						this->qTx.push(0x1B);this->qTx.push(0x5B);this->qTx.push(0x3C);this->qTx.push(0x31);
						this->qTx.push(0x68);
					}
					else{
						this->qTx.push(0x14);
					}
					this->qTx.push(0x0C);
					this->CONNECTEDSendCMD();
					break;
			}
		}
		
		void CONFIGUREReceiveCMD(){
			switch(this->subState){
				case 0 ... 2://local echo
					if (this->isPRO3CMD()&&this->vdts.sequence[2]==0x63&&this->vdts.sequence[3]==0x5A){
						if (this->parameters.echo.load(std::memory_order_relaxed)==(bool)(this->vdts.sequence[4]&0x02)) this->subState=3;
						else if (this->parameters.echo.load(std::memory_order_relaxed)) this->subState=2;
						else this->subState=1;
						this->CONFIGURESendCMD();
					}
					break;
				case 3://standard
					if (this->isPRO2CMD()&&this->vdts.sequence[2]==0x73){
						if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&0x01)==(bool)(this->vdts.sequence[3]&0x01)) this->subState=6;
						else if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&0x01)) this->subState=5;
						else this->subState=4;
						this->CONFIGURESendCMD();
					}
					break;
				case 4 ... 5://ack standard
					if (this->isACKCMD()&&this->vdts.sequence[1]==0x70){
						this->subState=6;
						this->CONFIGURESendCMD();
					}
					break;
				case 6 ... 8://keyboard
					if (this->isPRO3CMD()&&this->vdts.sequence[2]==0x73&&this->vdts.sequence[3]==0x59){
						if (this->parameters.extendedKeyboard.load(std::memory_order_relaxed)==(bool)(this->vdts.sequence[4]&0x01)) this->subState=9;
						else if (this->parameters.extendedKeyboard.load(std::memory_order_relaxed)) this->subState=8;
						else this->subState=7;
						this->CONFIGURESendCMD();
					}
					break;
				case 9 ... 13://case+page/roll
					if (this->isPRO2CMD()&&this->vdts.sequence[2]==0x73){
						if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&0x02)==(bool)(this->vdts.sequence[3]&0x02)){
							if ((!this->parameters.upperCase.load(std::memory_order_relaxed))==(bool)(this->vdts.sequence[3]&0x08)) this->subState=14;
							else if (this->parameters.upperCase.load(std::memory_order_relaxed)) this->subState=13;
							else this->subState=12;
						}
						else if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&0x02)) this->subState=11;
						else this->subState=10;
						this->CONFIGURESendCMD();
					}
					break;
				case 14://baudrate
					if (this->isPRO2CMD()&&this->vdts.sequence[2]==0x75){
						this->subState=15;
						this->CONFIGURESendCMD();
					}
					else{//fail
						unsigned char bdr=this->parameters.baudrate.load(std::memory_order_relaxed);
						if (bdr<2) this->parameters.baudrate.store(bdr+1,std::memory_order_relaxed);
						else if (bdr>2) this->parameters.baudrate.store(bdr+1,std::memory_order_relaxed);
						this->CONFIGURESendCMD();
					}
					break;
			}
		}
		
		void CONNECTEDSendCMD(){
			if (this->currentState!=this->CONNECTED){
				this->currentState=this->CONNECTED;
				this->subState=0;
			}
			switch (this->subState){
				case 0:
				{
					this->moveCursor(0,1);
					this->printString("` ");
					{
						std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
						int n=0;
						for (size_t i=0;i<32&&i<this->parameters.wsSplit.size();i++){
							n+=this->parameters.wsSplit[i];
						}
						this->print(this->parameters.wsBuffer.data(),n);
					}
					this->qTx.push(0x18);
					//this->qTx.push(0x1E);
					
					this->moveCursor(0,1);
					this->disconnect();
					char* url=this->getURL();
					this->connect(url);
					free(url);
					break;
				}
				case 1:
					if (this->qTx.empty()){//could not use this->TxEmpty -> deadlock
						this->connection_poll_anim=(this->connection_poll_anim+1)%4;
						//this->moveCursor(0,1);
						switch (this->connection_poll_anim){
							case 0:this->qTx.push(0x60);break;
							case 1:this->qTx.push(0x5C);break;
							case 2:this->qTx.push(0x7C);break;
							case 3:this->qTx.push(0x2F);break;
						}
						this->qTx.push(0x08);
						//this->qTx.push(0x0A);
					}
					break;
				case 2:
					this->printString("\x19\x2E\x0A\x1E");
					
					//cursor
					if ((bool)(this->parameters.display.load(std::memory_order_relaxed)&1)){
						this->qTx.push(0x1B);this->qTx.push(0x5B);this->qTx.push(0x3C);this->qTx.push(0x31);
						if (this->parameters.cursor.load(std::memory_order_relaxed)) this->qTx.push(0x6C);
						else this->qTx.push(0x68);
					}
					else{
						if (this->parameters.cursor.load(std::memory_order_relaxed)) this->qTx.push(0x11);
						else this->qTx.push(0x14);
					}
					//////////////////////////////////
					break;
				case 3:
				case 5:
				case 7:
					{
						std::queue<unsigned char> empty;
						this->qTx.swap(empty);//empty the queue
					}
					this->qRx.clear();
					this->qTx.push(0x1B);this->qTx.push(0x3A);this->qTx.push(0x6B);this->qTx.push(0x7F);
					break;
				case 4:
					this->print(reset_minitel,sizeof(reset_minitel)/sizeof(reset_minitel[0]));
					this->moveCursor(0,1);
					this->qTx.push(0x18);
					this->printString("! Erreur de connexion");
					this->qTx.push(0x1E);
					this->PARAMETERSSendCMD();
					break;
				case 6:
					this->print(reset_minitel,sizeof(reset_minitel)/sizeof(reset_minitel[0]));
					this->moveCursor(0,1);
					this->qTx.push(0x18);
					this->printString("* D\x19\x42""econnexion (serveur)");
					this->qTx.push(0x1E);
					this->UNINIT_MODULESendCMD();
					break;
				case 8:
					this->print(reset_minitel,sizeof(reset_minitel)/sizeof(reset_minitel[0]));
					this->moveCursor(0,1);
					this->qTx.push(0x18);
					this->printString("* D\x19\x42""econnexion (utilisateur)");
					this->qTx.push(0x1E);
					this->UNINIT_MODULESendCMD();
					break;
			}
		}
		
		void CONNECTEDReceiveCMD(){
			bool closeWS=false;
			{
				std::lock_guard<std::mutex> lock(this->pMQMutex);//protect qTx+subState
				switch (this->subState){
					case 2:
						if (this->isModuleForceRestCMD()){
							this->subState=7;
							closeWS=true;
						}
						break;
					case 3:
					case 5:
					case 7:
						if (this->isPRO2CMD()&&this->vdts.sequence[2]==0x75){
							this->subState++;
							this->CONNECTEDSendCMD();
						}
						break;
				}
			}
			
			if (closeWS) this->disconnect();//avoid deadlock
		}
		
		void CONNECTEDReceivePassthrough(unsigned char d){
			constexpr unsigned short P=0b0110100110010110;
			std::lock_guard<std::mutex> lock(this->pMQMutex);//protect qTx+subState
			if (this->subState==2){
				if (!this->parameters.parity.load(std::memory_order_relaxed)) d=((bool)(((P>>(d&0x0F))^(P>>(d>>4)))&0x01))?0x1A:d&0x7F;
				this->qRx.push_back(d);
			}
		}
		
		unsigned short connection_poll_div=0;
		constexpr static unsigned short connection_poll_02s=1920;
		unsigned char connection_poll_anim=0;
		void CONNECTEDPollCMD(){
			std::lock_guard<std::mutex> lock(this->pMQMutex);//protect qTx+subState
			
			if (this->subState==0||this->subState==1){
				this->connection_poll_div=(this->connection_poll_div+1)%this->connection_poll_02s;
				if (this->connection_poll_div==0){
					this->subState=1;
					this->CONNECTEDSendCMD();
				}
			}
		}
		
		void CONNECTEDRxWait(){
			if (!this->qRx.empty()){
				if (this->webSocket.getReadyState()==ix::ReadyState::Open) this->webSocket.sendBinary(this->qRx);
				this->qRx.clear();
			}
		}
		
		void connect(const char* url){
			//std::string serv="ws://go.minipavi.fr:8182";//"ws://localhost:8080";
			this->webSocket.setUrl(url);
			if (this->parameters.ping.load(std::memory_order_relaxed)==0) this->webSocket.setPingInterval(-1);
			else this->webSocket.setPingInterval(this->parameters.ping.load(std::memory_order_relaxed)*15);
			this->webSocket.disablePerMessageDeflate();
			this->webSocket.disableAutomaticReconnection();
			ix::SocketTLSOptions tlsOptions;
			tlsOptions.caFile = "NONE";//TODO: when TLS cert error will be fix, remove this option
			this->webSocket.setTLSOptions(tlsOptions);
			this->webSocket.setOnMessageCallback([this](const ix::WebSocketMessagePtr& msg){
				switch (msg->type){
					case ix::WebSocketMessageType::Error:
						{
							std::lock_guard<std::mutex> lock(this->pMQMutex);
							printf("WS: %s\n",msg->errorInfo.reason.c_str());
							this->subState=3;
							this->CONNECTEDSendCMD();
						}
						break;
					case ix::WebSocketMessageType::Open:
						{
							std::lock_guard<std::mutex> lock(this->pMQMutex);
							this->subState=2;
							this->CONNECTEDSendCMD();
						}
						break;
					case ix::WebSocketMessageType::Close:
						{
							std::lock_guard<std::mutex> lock(this->pMQMutex);
							if (this->subState==2){
								this->subState=5;
								this->CONNECTEDSendCMD();
							}
							if (this->subState==7) this->CONNECTEDSendCMD();
						}
						break;
					case ix::WebSocketMessageType::Message:
						{
							std::lock_guard<std::mutex> lock(this->pMQMutex);
							if (this->subState==2){
								for (unsigned int i=0;i<msg->str.length();i++) this->qTx.push((unsigned char)msg->str[i]);
							}
						}
						break;
					default:
						break;
				}
			});
			resetCurrentThreadAffinity();//reset thread affinity before creating new threads / a bit ugly but works
			this->webSocket.start();
			setCurrentThreadAffinity(getCurrentCPU());
		}
		void disconnect(){
			//if (this->webSocket.getReadyState()==ix::ReadyState::Open||this->webSocket.getReadyState()==ix::ReadyState::Connecting) 
			this->webSocket.stop();
		}
		
		void createVDT(){
			if (this->parameters.vdt.load(std::memory_order_relaxed)){
				time_t timestamp=time(NULL);
				struct tm* pTime=localtime(&timestamp);
				char filename[80];
				strftime(filename,80,"%Y-%m-%d_%H_%M_%S.vdt",pTime);
				std::filesystem::path path=std::filesystem::path(DATA_PATH);
				path/=std::filesystem::path("Websocket");
				if (!std::filesystem::is_directory(path)) std::filesystem::create_directories(path);
				path/=std::filesystem::path(filename);
				path=path.make_preferred();
				this->VDTFile=fopen(path.string().c_str(),"w");
			}
		}
		void logVDT(unsigned char d){
			if (this->VDTFile!=NULL){
				d&=0x7F;
				fwrite(&d,sizeof(unsigned char),1,this->VDTFile);
			}
		}
		void saveVDT(){
			if (this->VDTFile!=NULL){
				fclose(this->VDTFile);
				this->VDTFile=NULL;
			}
		}
		
		void printLineSeparator(unsigned char row){
			this->moveCursor(row,1);
			this->print(foreground_color_magenta,sizeof(foreground_color_magenta)/sizeof(foreground_color_magenta[0]));
			this->print(line_separator_40c,sizeof(line_separator_40c)/sizeof(line_separator_40c[0]));
		}
		void selectLineDynamic(bool s){
			this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
			if (s) this->print(background_color_white,sizeof(background_color_white)/sizeof(background_color_white[0]));
			else this->print(background_color_magenta,sizeof(background_color_magenta)/sizeof(background_color_magenta[0]));
			this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
			this->qTx.push(0x20);
		}
		void selectLineStatic(bool s){
			if (!s) this->print(foreground_color_magenta,sizeof(foreground_color_magenta)/sizeof(foreground_color_magenta[0]));
			else this->print(foreground_color_white,sizeof(foreground_color_white)/sizeof(foreground_color_white[0]));
		}
		void printString(const char* d){
			for (size_t i=0;i<strlen(d);i++) this->qTx.push(d[i]);
		}
		void print(const unsigned char*d, size_t s){
			for (size_t i=0;i<s;i++) this->qTx.push(d[i]);
		}
		
		void moveCursor(unsigned char row,unsigned char column){
			this->qTx.push(0x1F);this->qTx.push(0x40+row);this->qTx.push(0x40+column);
		}
		
		void changeSelection(unsigned char line){
			if (line>9){
				this->print(bell,sizeof(bell)/sizeof(bell[0]));
				return;
			}
			switch (this->parameters.currentLine){
				case 0:
					this->print(disable_cursor,sizeof(disable_cursor)/sizeof(disable_cursor[0]));
					this->print(default_upper_case,sizeof(default_upper_case)/sizeof(default_upper_case[0]));
					this->refreshURLLine(false);
					
					this->moveCursor(23,15);
					this->printString("\x1B\x45"" ligne pr\x19\x42""ec\x19\x42""edente""\x1B\x5A"" ""\x1B\x5D"" Retour ");
					break;
				case 1:
					this->moveCursor(5,2);
					this->selectLineDynamic(false);
					break;
				case 2:
					this->moveCursor(6,4);
					this->selectLineDynamic(false);
					break;
				case 3:
					this->moveCursor(7,6);
					this->selectLineDynamic(false);
					break;
				case 4:
					this->moveCursor(8,1);
					this->selectLineDynamic(false);
					break;
				case 5:
					this->moveCursor(9,6);
					this->selectLineDynamic(false);
					break;
				case 6:
					this->moveCursor(10,3);
					this->selectLineDynamic(false);
					break;
				case 7:
					this->moveCursor(11,5);
					this->selectLineDynamic(false);
					break;
				case 8:
					this->moveCursor(12,3);
					this->selectLineDynamic(false);
					break;
				case 9:
					this->moveCursor(13,3);
					this->selectLineDynamic(false);
					this->moveCursor(22,17);
					this->printString("\x1B\x45"" ligne suivante""\x1B\x5A"" ""\x1B\x5D"" Suite  ");
					break;
			}
			
			this->printContextMenu(line);
			
			switch (line){
				case 0:
					this->moveCursor(23,15);
					this->printString("\x18");
					
					this->refreshURLLine(true);
					//this->moveCursor(3,12);
					this->print(default_lower_case,sizeof(default_lower_case)/sizeof(default_lower_case[0]));
					this->print(enable_cursor,sizeof(enable_cursor)/sizeof(enable_cursor[0]));
					break;
				case 1:
					this->moveCursor(5,2);
					this->selectLineDynamic(true);
					break;
				case 2:
					this->moveCursor(6,4);
					this->selectLineDynamic(true);
					break;
				case 3:
					this->moveCursor(7,6);
					this->selectLineDynamic(true);
					break;
				case 4:
					this->moveCursor(8,1);
					this->selectLineDynamic(true);
					break;
				case 5:
					this->moveCursor(9,6);
					this->selectLineDynamic(true);
					break;
				case 6:
					this->moveCursor(10,3);
					this->selectLineDynamic(true);
					break;
				case 7:
					this->moveCursor(11,5);
					this->selectLineDynamic(true);
					break;
				case 8:
					this->moveCursor(12,3);
					this->selectLineDynamic(true);
					break;
				case 9:
					this->moveCursor(13,3);
					this->selectLineDynamic(true);
					this->moveCursor(22,17);
					this->printString("\x18");
					break;
			}
			this->parameters.currentLine=line;
		}
		
		void refreshURLLine(bool select){
			if (select) this->print(disable_cursor,sizeof(disable_cursor)/sizeof(disable_cursor[0]));
			this->moveCursor(3,8);
			
			this->selectLineStatic(select);
			this->printString("url:");
			if (select){
				this->selectLineStatic(false);
				this->printString(".\x12\x5C");
				this->moveCursor(4,12);
				this->selectLineStatic(false);
				this->printString(".\x12\x5C");
			}
			else{
				this->printString(" \x12\x5C");
				this->moveCursor(4,12);
				this->printString(" \x12\x5C");
			}
			this->moveCursor(3,12);
			this->selectLineStatic(select);
			{
			std::unique_lock<std::mutex> lock(this->parameters.wsMutex);
			if (this->parameters.wsSplit.size()<=29){
				this->print(this->parameters.wsBuffer.data(),this->parameters.wsBuffer.size());
				if (this->parameters.wsSplit.size()==29) this->moveCursor(4,12);
			}
			else{
				unsigned char l=0;
				for (unsigned char i=0;i<29;i++) l+=this->parameters.wsSplit[i];
				this->print(this->parameters.wsBuffer.data(),l);
				this->moveCursor(4,12);
				this->selectLineStatic(select);
				unsigned char* p=this->parameters.wsBuffer.data()+l;
				l=0;
				for (unsigned char i=29;i<std::min(2*29,(int)this->parameters.wsSplit.size());i++) l+=this->parameters.wsSplit[i];
				this->print(p,l);
				
			}
			}
			if (select) this->print(enable_cursor,sizeof(enable_cursor)/sizeof(enable_cursor[0]));
		}
		
		void printParametersStaticPage(){
			//char url[]="ws://localhost:8080";
			this->print(reset_minitel,sizeof(reset_minitel)/sizeof(reset_minitel[0]));
			this->print(disable_local_echo,sizeof(disable_local_echo)/sizeof(disable_local_echo[0]));
			//this->print(disable_cursor,sizeof(disable_cursor)/sizeof(disable_cursor[0]));
			this->print(clear_bulk,sizeof(clear_bulk)/sizeof(clear_bulk[0]));
			
			this->moveCursor(1,11);
			this->printString("CONNEXION WEBSOCKET");
			this->printLineSeparator(2);
			
			this->refreshURLLine(false);
			
			this->moveCursor(5,2);
			this->selectLineDynamic(false);
			this->printString("baudrate:");
			switch (this->parameters.baudrate.load(std::memory_order_relaxed)){
				case 0:this->printString("300 Bauds");break;
				case 1:this->printString("1200 Bauds");break;
				case 2:this->printString("4800 Bauds");break;
				case 3:this->printString("9600 Bauds");break;
			}
			
			this->moveCursor(6,4);
			this->selectLineDynamic(false);
			this->printString("format:");
			this->printString(this->parameters.parity.load(std::memory_order_relaxed)?"7bits+parit\x19\x42""e":"7bits");
			
			this->moveCursor(7,6);
			this->selectLineDynamic(false);
			this->printString("ping:");
			switch (this->parameters.ping.load(std::memory_order_relaxed)){
				case 0:this->printString("d\x19\x42""esactiv\x19\x42""e");break;
				case 1:this->printString("15 secondes");break;
				case 2:this->printString("30 secondes");break;
				case 3:this->printString("45 secondes");break;
			}
			
			this->moveCursor(8,1);
			this->selectLineDynamic(false);
			this->printString("affichage:");
			//this->printString(this->parameters.c80?"mixte":"vid\x19\x42""eotex");
			switch (this->parameters.display.load(std::memory_order_relaxed)){
				case 0:this->printString("page,vid\x19\x42""eotex");break;
				case 1:this->printString("page,t\x19\x42""el\x19\x42""einformatique");break;
				case 2:this->printString("rouleau,vid\x19\x42""eotex");break;
				case 3:this->printString("rouleau,t\x19\x42""el\x19\x42""einformatique");break;
			}
			
			this->moveCursor(9,6);
			this->selectLineDynamic(false);
			this->printString("\x19\x42""echo:");
			this->printString(this->parameters.echo.load(std::memory_order_relaxed)?"oui":"non");
			
			this->moveCursor(10,3);
			this->selectLineDynamic(false);
			this->printString("clavier:");
			this->printString(this->parameters.extendedKeyboard.load(std::memory_order_relaxed)?"\x19\x42""etendu":"simple");
			
			this->moveCursor(11,5);
			this->selectLineDynamic(false);
			this->printString("casse:");
			this->printString(this->parameters.upperCase.load(std::memory_order_relaxed)?"majuscule":"minuscule");
			
			this->moveCursor(12,3);
			this->selectLineDynamic(false);
			this->printString("curseur:");
			this->printString(this->parameters.cursor.load(std::memory_order_relaxed)?"visible":"invisible");
			
			this->moveCursor(13,3);
			this->selectLineDynamic(false);
			this->printString("journal:");
			this->printString(this->parameters.vdt.load(std::memory_order_relaxed)?"fichier .vdt":"d""\x19\x42""esactiv""\x19\x42""e");
			
			this->printLineSeparator(14);
			
			//this->printContextMenu(this->parameters.currentLine);
			
			this->printLineSeparator(21);
			
			this->moveCursor(22,17);
			this->printString("\x1B\x45"" ligne suivante""\x1B\x5A"" ""\x1B\x5D"" Suite  ");
			
			this->moveCursor(23,15);
			this->printString("\x1B\x45"" ligne pr\x19\x42""ec\x19\x42""edente""\x1B\x5A"" ""\x1B\x5D"" Retour ");
			
			this->moveCursor(24,23);
			this->print(foreground_color_magenta,sizeof(foreground_color_magenta)/sizeof(foreground_color_magenta[0]));
			this->printString("connexion");
			this->print(underline,sizeof(underline)/sizeof(underline[0]));
			this->printString(" ");
			this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
			this->printString(" Envoi  ");
		}
		
		void printContextMenu(unsigned char line){
			this->moveCursor(17,16);
			this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
			this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
			this->printString("\x18\x0A\x18\x0A\x18\x0A\x18");
			//this->printString(" \x12\x7F""\x12\x7F""\x12\x7F""\x12\x7F""\x12\x5B");//7*40
			this->moveCursor(15,1);
			if (line==0){
				this->printString("TAPEZ L'URL DU WEBSOCKET\x18");
			}
			else{
				this->printString("DEFILEZ LES CHOIX:\x18");
				this->print(foreground_color_magenta,sizeof(foreground_color_magenta)/sizeof(foreground_color_magenta[0]));
				this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
				this->printString("   Espace   ");
			}
			switch (line){
				case 1:
					this->moveCursor(17,15);
					this->selectLineDynamic(this->parameters.baudrate.load(std::memory_order_relaxed)==0);
					this->printString("300 Bauds");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.baudrate.load(std::memory_order_relaxed)==1);
					this->printString("1200 Bauds");
					this->moveCursor(19,15);
					this->selectLineDynamic(this->parameters.baudrate.load(std::memory_order_relaxed)==2);
					this->printString("4800 Bauds");
					this->moveCursor(20,15);
					this->selectLineDynamic(this->parameters.baudrate.load(std::memory_order_relaxed)==3);
					this->printString("9600 Bauds");
					break;
				case 2:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.parity.load(std::memory_order_relaxed));
					this->printString("7bits");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.parity.load(std::memory_order_relaxed));
					this->printString("7bits+parit\x19\x42""e");
					break;
				case 3:
					this->moveCursor(17,15);
					this->selectLineDynamic(this->parameters.ping.load(std::memory_order_relaxed)==0);
					this->printString("d\x19\x42""esactiv\x19\x42""e");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.ping.load(std::memory_order_relaxed)==1);
					this->printString("15 secondes");
					this->moveCursor(19,15);
					this->selectLineDynamic(this->parameters.ping.load(std::memory_order_relaxed)==2);
					this->printString("30 secondes");
					this->moveCursor(20,15);
					this->selectLineDynamic(this->parameters.ping.load(std::memory_order_relaxed)==3);
					this->printString("45 secondes");
					break;
				case 4:
					this->moveCursor(17,15);
					this->selectLineDynamic(this->parameters.display.load(std::memory_order_relaxed)==0);
					this->printString("page,vid\x19\x42""eotex");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.display.load(std::memory_order_relaxed)==1);
					this->printString("page,t\x19\x42""el\x19\x42""einformatique");
					this->moveCursor(19,15);
					this->selectLineDynamic(this->parameters.display.load(std::memory_order_relaxed)==2);
					this->printString("rouleau,vid\x19\x42""eotex");
					this->moveCursor(20,15);
					this->selectLineDynamic(this->parameters.display.load(std::memory_order_relaxed)==3);
					this->printString("rouleau,t\x19\x42""el\x19\x42""einformatique");
					break;
				case 5:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.echo.load(std::memory_order_relaxed));
					this->printString("non");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.echo.load(std::memory_order_relaxed));
					this->printString("oui");
					break;
				case 6:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.extendedKeyboard.load(std::memory_order_relaxed));
					this->printString("simple");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.extendedKeyboard.load(std::memory_order_relaxed));
					this->printString("\x19\x42""etendu");
					break;
				case 7:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.upperCase.load(std::memory_order_relaxed));
					this->printString("minuscule");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.upperCase.load(std::memory_order_relaxed));
					this->printString("majuscule");
					break;
				case 8:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.cursor.load(std::memory_order_relaxed));
					this->printString("invisible");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.cursor.load(std::memory_order_relaxed));
					this->printString("visible");
					break;
				case 9:
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.vdt.load(std::memory_order_relaxed));
					this->printString("d""\x19\x42""esactiv""\x19\x42""e");
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.vdt.load(std::memory_order_relaxed));
					this->printString("fichier .vdt");
					break;
			}
			
		}
		void cycleParameterOption(unsigned char line){
			switch (line){
				case 1://baudrate
					this->moveCursor(17+this->parameters.baudrate.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(false);
					this->parameters.baudrate.store((this->parameters.baudrate.load(std::memory_order_relaxed)+1)%4,std::memory_order_relaxed);
					this->moveCursor(17+this->parameters.baudrate.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(true);
					this->moveCursor(5,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					switch (this->parameters.baudrate.load(std::memory_order_relaxed)){
						case 0:this->printString("300 Bauds\x18");break;
						case 1:this->printString("1200 Bauds\x18");break;
						case 2:this->printString("4800 Bauds\x18");break;
						case 3:this->printString("9600 Bauds\x18");break;
					}
					break;
				case 2://parity
					this->parameters.parity.store(!this->parameters.parity.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(6,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.parity.load(std::memory_order_relaxed)?"7bits+parit\x19\x42""e\x18":"7bits\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.parity.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.parity.load(std::memory_order_relaxed));
					break;
				case 3://ping
					this->moveCursor(17+this->parameters.ping.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(false);
					this->parameters.ping.store((this->parameters.ping.load(std::memory_order_relaxed)+1)%4,std::memory_order_relaxed);
					this->moveCursor(17+this->parameters.ping.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(true);
					this->moveCursor(7,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					switch (this->parameters.ping.load(std::memory_order_relaxed)){
						case 0:this->printString("d\x19\x42""esactiv\x19\x42""e\x18");break;
						case 1:this->printString("15 secondes\x18");break;
						case 2:this->printString("30 secondes\x18");break;
						case 3:this->printString("45 secondes\x18");break;
					}
					break;
				case 4://display
					/*this->parameters.c80=!this->parameters.c80;
					this->moveCursor(8,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.c80?"mixte\x18":"vid\x19\x42""eotex\x18");
					this->moveCursor(16,15);
					this->selectLineDynamic(!this->parameters.c80);
					this->moveCursor(17,15);
					this->selectLineDynamic(this->parameters.c80);*/
					this->moveCursor(17+this->parameters.display.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(false);
					this->parameters.display.store((this->parameters.display.load(std::memory_order_relaxed)+1)%4,std::memory_order_relaxed);
					this->moveCursor(17+this->parameters.display.load(std::memory_order_relaxed),15);
					this->selectLineDynamic(true);
					this->moveCursor(8,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					switch (this->parameters.display.load(std::memory_order_relaxed)){
						case 0:this->printString("page,vid\x19\x42""eotex\x18");break;
						case 1:this->printString("page,t\x19\x42""el\x19\x42""einformatique\x18");break;
						case 2:this->printString("rouleau,vid\x19\x42""eotex\x18");break;
						case 3:this->printString("rouleau,t\x19\x42""el\x19\x42""einformatique\x18");break;
					}
					break;
				case 5://echo
					this->parameters.echo.store(!this->parameters.echo.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(9,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.echo.load(std::memory_order_relaxed)?"oui\x18":"non\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.echo.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.echo.load(std::memory_order_relaxed));
					break;
				case 6://keyboard
					this->parameters.extendedKeyboard.store(!this->parameters.extendedKeyboard.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(10,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.extendedKeyboard.load(std::memory_order_relaxed)?"\x19\x42""etendu\x18":"simple\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.extendedKeyboard.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.extendedKeyboard.load(std::memory_order_relaxed));
					break;
				case 7://case
					this->parameters.upperCase.store(!this->parameters.upperCase.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(11,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.upperCase.load(std::memory_order_relaxed)?"majuscule\x18":"minuscule\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.upperCase.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.upperCase.load(std::memory_order_relaxed));
					break;
				case 8://cursor
					this->parameters.cursor.store(!this->parameters.cursor.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(12,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.cursor.load(std::memory_order_relaxed)?"visible\x18":"invisible\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.cursor.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.cursor.load(std::memory_order_relaxed));
					break;
				case 9://vdt
					this->parameters.vdt.store(!this->parameters.vdt.load(std::memory_order_relaxed),std::memory_order_relaxed);
					this->moveCursor(13,12);
					this->print(foreground_color_black,sizeof(foreground_color_black)/sizeof(foreground_color_black[0]));
					this->print(swap_color,sizeof(swap_color)/sizeof(swap_color[0]));
					this->printString(this->parameters.vdt.load(std::memory_order_relaxed)?"fichier .vdt\x18":"d""\x19\x42""esactiv""\x19\x42""e\x18");
					this->moveCursor(17,15);
					this->selectLineDynamic(!this->parameters.vdt.load(std::memory_order_relaxed));
					this->moveCursor(18,15);
					this->selectLineDynamic(this->parameters.vdt.load(std::memory_order_relaxed));
					break;
			}
		}
};

class WebsocketModule: public SimplifiedMinitelNetworkAppWebsocket{
	public:
		void widget(){
			ImGui::SeparatorText("Prise péri-informatique");
			if (ImGui::TreeNode("Connexion Websocket")){
				ImGui::Text("Accès au service: Shift+Connexion/Fin W");
				ImGui::Text("Arrêt du service: Shift+Connexion/Fin x2");
				ImGui::TextDisabled("Certaines associations de paramètres peuvent ne pas être interprétés par le minitel.");
				ImGui::TextDisabled("Les Websockets sécurisés (wss) sont aussi pris en charge.");
				
				std::filesystem::path path=std::filesystem::path(DATA_PATH);
				path/=std::filesystem::path("Websocket");
				path=path.make_preferred();
				ImGui::TextLinkOpenURL("Ouvrir le dossier des enregistrements vidéotex",std::filesystem::absolute(path).string().c_str());
				
				ImGui::TreePop();
			}
		}
		
		void importConfig(cJSON* config){
			cJSON* param=cJSON_GetObjectItemCaseSensitive(config,"URL");
			if (cJSON_IsString(param)){
				this->setURL(param->valuestring);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"baudrate");
			if (cJSON_IsNumber(param)&&param->valueint>=0&&param->valueint<4){
				this->parameters.baudrate.store(param->valueint,std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"parity");
			if (cJSON_IsBool(param)){
				this->parameters.parity.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"ping");
			if (cJSON_IsNumber(param)&&param->valueint>=0&&param->valueint<4){
				this->parameters.ping.store(param->valueint,std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"display");
			if (cJSON_IsNumber(param)&&param->valueint>=0&&param->valueint<4){
				this->parameters.display.store(param->valueint,std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"echo");
			if (cJSON_IsBool(param)){
				this->parameters.echo.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"extended keyboard");
			if (cJSON_IsBool(param)){
				this->parameters.extendedKeyboard.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"uppercase");
			if (cJSON_IsBool(param)){
				this->parameters.upperCase.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"cursor");
			if (cJSON_IsBool(param)){
				this->parameters.cursor.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
			param=cJSON_GetObjectItemCaseSensitive(config,"vdt");
			if (cJSON_IsBool(param)){
				this->parameters.vdt.store(cJSON_IsTrue(param),std::memory_order_relaxed);
			}
		}
		
		void exportConfig(cJSON* config){
			char* url=this->getURL();
			cJSON_AddStringToObject(config,"URL",url);
			free(url);
			cJSON_AddNumberToObject(config,"baudrate",this->parameters.baudrate.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"parity",this->parameters.parity.load(std::memory_order_relaxed));
			cJSON_AddNumberToObject(config,"ping",this->parameters.ping.load(std::memory_order_relaxed));
			cJSON_AddNumberToObject(config,"display",this->parameters.display.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"echo",this->parameters.echo.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"extended keyboard",this->parameters.extendedKeyboard.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"uppercase",this->parameters.upperCase.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"cursor",this->parameters.cursor.load(std::memory_order_relaxed));
			cJSON_AddBoolToObject(config,"vdt",this->parameters.vdt.load(std::memory_order_relaxed));
		}
};
#endif