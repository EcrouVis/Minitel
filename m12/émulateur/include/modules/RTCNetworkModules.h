#ifndef RTC_NETWORK_MODULES_H
#define RTC_NETWORK_MODULES_H

#include "circuit/RTC/RTCNetwork.h"

#include <functional>
#include <cmath>
#include "circuit/PhoneLine.h"
#include "encoding.h"
#include <mutex>
#include <ixwebsocket/IXWebSocket.h>
#include "imgui.h"
#include "cJSON/cJSON.h"

#include "desktop/thread_affinity.h"
#include "compiler/macros.h"

class RTCServiceWebsocket: public RTCDigitalService{
	public:
		RTCServiceWebsocket (std::vector<unsigned char> num, const char* url):phoneNumber(num),url(url){
		}
		
		virtual enum PhoneNumberState isCalled(std::vector<unsigned char>* pPhoneNumber) override final {
			if (pPhoneNumber->size()>this->phoneNumber.size()) return NOT_PHONE_NUMBER;
			for (size_t i=0;i<pPhoneNumber->size();i++){
				if (this->phoneNumber[i]!=(*pPhoneNumber)[i]) return NOT_PHONE_NUMBER;
			}
			if (pPhoneNumber->size()==this->phoneNumber.size()) return PHONE_NUMBER_FINISHED;
			return PHONE_NUMBER_ONGOING;
		}
		
	private:
		unsigned char waitConnectionACK=0;
	
		std::vector<unsigned char> qRx;
		std::queue<unsigned char> qTx;
		
		ix::WebSocket webSocket;
		std::mutex wsMutex;
		
		std::vector<unsigned char> phoneNumber;
		const char* url;
		
		void RxUpdate(unsigned char d) override final{
			std::lock_guard<std::mutex> lock(this->wsMutex);
			constexpr unsigned short P=0b0110100110010110;
			d=((bool)(((P>>(d&0x0F))^(P>>(d>>4)))&0x01))?0x1A:d&0x7F;
			this->qRx.push_back(d);
			
			switch (this->waitConnectionACK){
				case 0:
					if (d==0x13) this->waitConnectionACK=1;
					break;
				case 1:
					if (d==0x53) this->waitConnectionACK=2;
					break;
			}
		}
		
		void RxWaiting() override final{
			if (!this->qRx.empty()){
				if (this->webSocket.getReadyState()==ix::ReadyState::Open) this->webSocket.sendBinary(this->qRx);
				this->qRx.clear();
			}
		}
		
		virtual std::pair<bool,unsigned char> TxNext() override final{
			std::pair<bool,unsigned char> d;
			if (this->waitConnectionACK<2){
				d=std::pair<bool,unsigned char>(false,0);
			}
			else{
				std::lock_guard<std::mutex> lock(this->wsMutex);
				constexpr unsigned short P=0b0110100110010110;
				if ((bool)this->qTx.size()){
					unsigned char v=this->qTx.front();
					v^=((P>>(v&0x0F))^(P>>(v>>4)))<<7;
					d=std::pair<bool,unsigned char>(true,v);
					this->qTx.pop();
				}
				else{
					d=std::pair<bool,unsigned char>(false,0);
				}
			}
			return d;
		}
		
		void Uninit() override final{
			this->webSocket.stop();
		}
		
		void Init() override final{
			this->waitConnectionACK=0;
			
			{
				std::lock_guard<std::mutex> lock(this->wsMutex);
				this->qRx.clear();
				std::queue<unsigned char> empty;
				std::swap(qTx,empty);
			}
			
			this->webSocket.setUrl(this->url);
			this->webSocket.setPingInterval(45);
			this->webSocket.disablePerMessageDeflate();
			this->webSocket.disableAutomaticReconnection();
			ix::SocketTLSOptions tlsOptions;
			tlsOptions.caFile = "NONE";//TODO: when TLS cert error will be fix, remove this option
			this->webSocket.setTLSOptions(tlsOptions);
			this->webSocket.setOnMessageCallback([this](const ix::WebSocketMessagePtr& msg){
				switch (msg->type){
					case ix::WebSocketMessageType::Error:
						printf("WS: %s\n",msg->errorInfo.reason.c_str());
						break;
					case ix::WebSocketMessageType::Open:
						break;
					case ix::WebSocketMessageType::Close:
						break;
					case ix::WebSocketMessageType::Message:
						{
							std::lock_guard<std::mutex> lock(this->wsMutex);
							for (unsigned int i=0;i<msg->str.length();i++) this->qTx.push((unsigned char)msg->str[i]);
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
};

class RTCMinipaviModule: public RTCServiceWebsocket{
	public:
		RTCMinipaviModule():RTCServiceWebsocket(
			std::vector<unsigned char>{0,9,7,2,1,0,1,7,2,1},
#if defined(M12_USE_TLS)
			"wss://go.minipavi.fr:8181"
#else
			"ws://go.minipavi.fr:8182"
#endif
		){
		}
		
		void widget(){
			if (ImGui::TreeNode("Minipavi")){
				ImGui::Text("N° de téléphone: 09 72 10 17 21");
				
				ImGui::TextDisabled("Connexion au websocket Minipavi via le modem.");
				ImGui::TextDisabled("Le débit est de 1200Bauds en réception et 75Bauds en émission.");
				
				ImGui::TreePop();
			}
		}
};

class RTCHackerModule: public RTCServiceWebsocket{
	public:
		RTCHackerModule():RTCServiceWebsocket(std::vector<unsigned char>{0,9,7,2,5,2,7,2,5,2},"ws://mntl.joher.com:2018/?echo"){
		}
		
		void widget(){
			if (ImGui::TreeNode("3614 Hacker")){
				ImGui::Text("N° de téléphone: 09 72 52 72 52");
				
				ImGui::TextDisabled("Connexion au websocket 3614 Hacker via le modem.");
				ImGui::TextDisabled("Le débit est de 1200Bauds en réception et 75Bauds en émission.");
				
				ImGui::TreePop();
			}
		}
};

#endif