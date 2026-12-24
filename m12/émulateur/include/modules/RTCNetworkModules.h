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


class RTCServiceAudio: public RTCService{
	public:
		//video thread
		RTCServiceAudio(ma_device* pDevice,unsigned long bufLength):pAudioDevice(pDevice),bufferLength(bufLength){
			ma_pcm_rb_init(ma_format_f32, 1, bufLength, NULL, NULL, &(this->rbPlayback));
			ma_pcm_rb_init(ma_format_f32, 1, bufLength, NULL, NULL, &(this->rbCapture));
			
			this->deviceConfig = ma_device_config_init(ma_device_type_duplex);
			this->deviceConfig.playback.format   = ma_format_f32;
			this->deviceConfig.playback.channels = 1;
			this->deviceConfig.capture.format   = ma_format_f32;
			this->deviceConfig.capture.channels = 1;
			this->deviceConfig.sampleRate        = 0;
			//this->deviceConfig.noFixedSizedCallback=true;//don't play nice with ma_share_mode_exclusive if the audio thread skip samples (for wasapi)
			this->deviceConfig.periodSizeInFrames = 128;
			this->deviceConfig.wasapi.noAutoConvertSRC = true;
			this->deviceConfig.performanceProfile = ma_performance_profile_low_latency;//make audio thread prioritized to avoid dropping frames
			this->deviceConfig.wasapi.usage = ma_wasapi_usage_pro_audio;
			//this->deviceConfig.playback.shareMode = ma_share_mode_exclusive;//make playback device exclusive to avoid interferences with other programs /-> disabled because miniaudio could have desync issues at the moment
			
			if (ma_context_init(NULL, 0, NULL, &(this->miniaudioContext)) != MA_SUCCESS) {
				printf("Failed to initialize context.\n");
				exit(-1);
			}
			this->updateAudioDevices();
		}
		~RTCServiceAudio(){
			ma_pcm_rb_uninit(&(this->rbPlayback));
			ma_pcm_rb_uninit(&(this->rbCapture));
			
			ma_context_uninit(&(this->miniaudioContext));
		}
		
		bool isActive(){
			return this->selected.load(std::memory_order_acquire);
		}
		
		bool initDevice(void* audio_thread_context, void (*audio_thread_callback)(ma_device*, void*, const void*, ma_uint32)){
			this->updateAudioDevices();
			this->deviceConfig.capture.pDeviceID=NULL;
			this->deviceConfig.playback.pDeviceID=NULL;
			for (ma_uint32 iDevice = 0; iDevice < this->captureDeviceCount; ++iDevice) {
				if (ma_device_id_equal(&(this->captureDeviceId),&(this->pCaptureDeviceInfos[iDevice].id))){
					this->deviceConfig.capture.pDeviceID=&(this->captureDeviceId);
					break;
				}
			}
			for (ma_uint32 iDevice = 0; iDevice < this->playbackDeviceCount; ++iDevice) {
				if (ma_device_id_equal(&(this->playbackDeviceId),&(this->pPlaybackDeviceInfos[iDevice].id))){
					this->deviceConfig.playback.pDeviceID=&(this->playbackDeviceId);
					break;
				}
			}
			if (this->deviceConfig.capture.pDeviceID==NULL){
				constexpr static char msg[]="Entrée audio non spécifiée.";
				getNotificationServer()->notify(msg,ImVec4(1,0.5,0,1));
			}
			if (this->deviceConfig.playback.pDeviceID==NULL){
				constexpr static char msg[]="Sortie audio non spécifiée.";
				getNotificationServer()->notify(msg,ImVec4(1,0.5,0,1));
			}
			
			this->deviceConfig.dataCallback=audio_thread_callback;
			this->deviceConfig.pUserData=audio_thread_context;
			
			if (ma_device_init(NULL, &(this->deviceConfig), this->pAudioDevice) != MA_SUCCESS) {
				constexpr static char msg[]="Erreur lors de l'initialisation du thread audio.";
				getNotificationServer()->notify(msg,ImVec4(1,0,0,1));
				this->uninitDevice();
				return false;
			}
			if (ma_device_start(this->pAudioDevice) != MA_SUCCESS) {
				constexpr static char msg[]="Erreur lors de l'activation du thread audio.";
				getNotificationServer()->notify(msg,ImVec4(1,0,0,1));
				this->uninitDevice();
				return false;
			}
			this->lineOutput=true;
			return true;
		}
		
		void uninitDevice(){
			this->lineOutput=false;
			if (ma_device_get_state(this->pAudioDevice)!=ma_device_state_uninitialized) ma_device_uninit(this->pAudioDevice);
		}
		
		//emulation thread
		virtual enum PhoneNumberState isCalled(std::vector<unsigned char>* pPhoneNumber) override final {
			if (pPhoneNumber->size()>sizeof(this->phoneNumber)/sizeof(this->phoneNumber[0])) return NOT_PHONE_NUMBER;
			for (size_t i=0;i<pPhoneNumber->size();i++){
				if (this->phoneNumber[i]!=(*pPhoneNumber)[i]) return NOT_PHONE_NUMBER;
			}
			if (pPhoneNumber->size()==sizeof(this->phoneNumber)/sizeof(this->phoneNumber[0])) return PHONE_NUMBER_FINISHED;
			return PHONE_NUMBER_ONGOING;
		}
		
		virtual void phoneLineChangeIn(unsigned short s) override final{
			bool sel=this->selected.load(std::memory_order_relaxed);
			if (((bool)(s&line_Closed))!=sel){
				this->selected.store(!sel,std::memory_order_release);
				if (!sel) this->sendPhoneLine(line_analog);
			}
		}
		virtual float getPhoneLineSample(unsigned long sr) override final{
			this->sampleIn=0;
			if (ma_pcm_rb_available_read(&(this->rbCapture))!=0){
				ma_uint32 framesToRead=1;
				void* pMappedBuffer;
				ma_pcm_rb_acquire_read(&(this->rbCapture), &framesToRead, &pMappedBuffer);
				this->sampleIn=*((float*)pMappedBuffer);
				ma_pcm_rb_commit_read(&(this->rbCapture), 1);
			}
			
			return this->sampleIn;
		}
		virtual void setPhoneLineSample(float s) override final{
			s-=this->sampleIn;//reduce echo
			
			if (ma_pcm_rb_available_write(&(this->rbPlayback))!=0){
				ma_uint32 framesToWrite=1;
				void* pMappedBuffer;
				ma_pcm_rb_acquire_write(&(this->rbPlayback), &framesToWrite, &pMappedBuffer);
				*((float*)pMappedBuffer)=s;
				ma_pcm_rb_commit_write(&(this->rbPlayback), 1);
			}
		};
	
		//audio thread
		ma_uint32 getBufferLength(){
			return this->bufferLength;
		}
		ma_uint32 AudioIO(float* pInput, float* pOutput, ma_uint32 frameCount){
			ma_uint32 frames=ma_pcm_rb_available_read(&(this->rbPlayback));
			ma_uint32 framesRemaining;
			if (frames>=frameCount){
				framesRemaining=frames-frameCount;
				frames=frameCount;
			}
			else framesRemaining=0;
			
			ma_uint32 frameIndex=0;
			void* pMappedBuffer;
			while (frames!=frameIndex){
				ma_uint32 framesToRead=frames-frameIndex;
				ma_pcm_rb_acquire_read(&(this->rbPlayback), &framesToRead, &pMappedBuffer);
				ma_mix_pcm_frames_f32(&(pOutput[frameIndex]), (const float*)pMappedBuffer, framesToRead,1,this->volumeOut.load(std::memory_order_relaxed));
				frameIndex+=framesToRead;
				ma_pcm_rb_commit_read(&(this->rbPlayback), framesToRead);
			}
			
			frames=ma_pcm_rb_available_write(&(this->rbCapture));
			if (frames>=frameCount){
				frames=frameCount;
			}
			frameIndex=0;
			while (frames!=frameIndex){
				ma_uint32 framesToWrite=frames-frameIndex;
				ma_pcm_rb_acquire_write(&(this->rbCapture), &framesToWrite, &pMappedBuffer);
				//ma_copy_pcm_frames(pMappedBuffer, (const float*)&(pInput[frameIndex]), framesToWrite, ma_format_f32, 1);
				ma_copy_and_apply_volume_factor_pcm_frames_f32((float*)pMappedBuffer, (const float*)&(pInput[frameIndex]), framesToWrite, 1, this->volumeIn.load(std::memory_order_relaxed));
				frameIndex+=framesToWrite;
				ma_pcm_rb_commit_write(&(this->rbCapture), framesToWrite);
			}
			
			return framesRemaining;
		}
	protected:
		ma_device* pAudioDevice=NULL;
		bool lineOutput=false;
		
		ma_device_config deviceConfig;
		ma_device_id captureDeviceId={0};
		ma_device_id playbackDeviceId={0};
		
		ma_context miniaudioContext;
		ma_device_info* pPlaybackDeviceInfos;
		ma_uint32 playbackDeviceCount;
		ma_device_info* pCaptureDeviceInfos;
		ma_uint32 captureDeviceCount;
		
		void updateAudioDevices(){
			if ( ma_context_get_devices(&(this->miniaudioContext), &(this->pPlaybackDeviceInfos), &(this->playbackDeviceCount), &(this->pCaptureDeviceInfos), &(this->captureDeviceCount))!= MA_SUCCESS) {
				printf("Failed to retrieve device information.\n");
			}
		}
		
		void setVolumeOutdB(float v){
			this->volumeOut.store(pow(10.,v/20.),std::memory_order_relaxed);
		}
		void setVolumeIndB(float v){
			this->volumeIn.store(pow(10.,v/20.),std::memory_order_relaxed);
		}
	private:
		std::atomic_bool selected=false;
		float sampleIn=0;
		
		static constexpr unsigned char phoneNumber[]={0,0,0,0};
		
		ma_pcm_rb rbPlayback;
		ma_pcm_rb rbCapture;
		unsigned long bufferLength;
		
		std::atomic<float> volumeOut=1.;
		std::atomic<float> volumeIn=1.;
		
};

class RTCAudioModule: public RTCServiceAudio{
	public:
		using RTCServiceAudio::RTCServiceAudio;
		
		bool widget(){
			bool s=false;
			if (ImGui::TreeNode("Interface audio")){
				ImGui::Text("N° de téléphone: 00 00");
				ImGui::Text("Ou ");
				ImGui::SameLine();
				s=ImGui::Button("Appeler le minitel");
				
				this->IOSelectionWidget();
				
				ImGui::Text("Gain d'entrée:");
				ImGui::Indent();
				if (ImGui::SliderFloat("##phone_line_volume_in", &(this->dBIn), -30., 30., "%.1fdB")) this->setVolumeIndB(this->dBIn);
				ImGui::Unindent();
				ImGui::Text("Gain de sortie:");
				ImGui::Indent();
				if (ImGui::SliderFloat("##phone_line_volume_out", &(this->dBOut), -30, 0, "%.1fdB")) this->setVolumeOutdB(this->dBOut);
				ImGui::Unindent();
				ImGui::TextDisabled("Pour que la réception s'effectue correctement, il est peut être nécessaire de désactiver la réduction de bruit au niveau du driver.");
				ImGui::TextDisabled("Quand cette interface est utilisée, les sons venant du buzzer et du haut-parleur sont désactivés.");
				
				ImGui::TreePop();
			}
			return s;
		}
		
		void importConfig(cJSON* config){
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(config,"capture device id");
			if (cJSON_IsString(c_param)){
				size_t sdid;
				unsigned char* did=Base64Decode(c_param->valuestring,&sdid);
				memcpy(&(this->captureDeviceId),did,sdid>sizeof(this->captureDeviceId)?sizeof(this->captureDeviceId):sdid);
				free(did);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"playback device id");
			if (cJSON_IsString(c_param)){
				size_t sdid;
				unsigned char* did=Base64Decode(c_param->valuestring,&sdid);
				memcpy(&(this->playbackDeviceId),did,sdid>sizeof(this->playbackDeviceId)?sizeof(this->playbackDeviceId):sdid);
				free(did);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"capture gain");
			if (cJSON_IsNumber(c_param)){
				this->dBIn=c_param->valuedouble;
				this->setVolumeIndB(this->dBIn);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(config,"playback gain");
			if (cJSON_IsNumber(c_param)){
				this->dBOut=c_param->valuedouble;
				this->setVolumeOutdB(this->dBOut);
			}
		}
		void exportConfig(cJSON* config){
			size_t sdid=sizeof(this->captureDeviceId);
			while (sdid>1&&((unsigned char*)&(this->captureDeviceId))[sdid-1]==0) sdid--;
			char* did=Base64Encode((unsigned char*)&(this->captureDeviceId),sdid);
			cJSON_AddStringToObject(config,"capture device id",did);
			free(did);
			sdid=sizeof(this->playbackDeviceId);
			while (sdid>1&&((unsigned char*)&(this->playbackDeviceId))[sdid-1]==0) sdid--;
			did=Base64Encode((unsigned char*)&(this->playbackDeviceId),sdid);
			cJSON_AddStringToObject(config,"playback device id",did);
			free(did);
			cJSON_AddNumberToObject(config,"capture gain",this->dBIn);
			cJSON_AddNumberToObject(config,"playback gain",this->dBOut);
		}
	private:
		float dBIn=0;
		float dBOut=0;
		
		void IOSelectionWidget(){
			ssize_t captureDeviceIndex=-1;
			for (ma_uint32 iDevice = 0; iDevice < this->captureDeviceCount; ++iDevice) {
				if (ma_device_id_equal(&(this->captureDeviceId),&(this->pCaptureDeviceInfos[iDevice].id))){
					this->captureDeviceId=this->pCaptureDeviceInfos[iDevice].id;
					captureDeviceIndex=iDevice;
					break;
				}
			}
			
			ssize_t playbackDeviceIndex=-1;
			for (ma_uint32 iDevice = 0; iDevice < this->playbackDeviceCount; ++iDevice) {
				if (ma_device_id_equal(&(this->playbackDeviceId),&(this->pPlaybackDeviceInfos[iDevice].id))){
					this->playbackDeviceId=this->pPlaybackDeviceInfos[iDevice].id;
					playbackDeviceIndex=iDevice;
					break;
				}
			}
			
			bool audioPhoneLineUsed=(ma_device_get_state(this->pAudioDevice)!=ma_device_state_uninitialized)&&this->lineOutput;
			if (audioPhoneLineUsed) ImGui::BeginDisabled();
				ImGui::Text("Entrée audio:");
				ImGui::Indent();
				bool ret=ImGui::BeginCombo("##phone_line_input", captureDeviceIndex<0?"":this->pCaptureDeviceInfos[captureDeviceIndex].name,0);
				if (ImGui::IsItemActivated()) this->updateAudioDevices();
				if (ret){
					for (ma_uint32 iDevice = 0; iDevice < this->captureDeviceCount; ++iDevice) {
						if (ImGui::Selectable( this->pCaptureDeviceInfos[iDevice].name)){
							this->captureDeviceId=this->pCaptureDeviceInfos[iDevice].id;
							this->updateAudioDevices();
						}
					}
					ImGui::EndCombo();
				}
				ImGui::Unindent();
				
				ImGui::Text("Sortie audio:");
				ImGui::Indent();
				ret=ImGui::BeginCombo("##phone_line_output", playbackDeviceIndex<0?"":this->pPlaybackDeviceInfos[playbackDeviceIndex].name,0);
				if (ImGui::IsItemActivated()) this->updateAudioDevices();
				if (ret){
					for (ma_uint32 iDevice = 0; iDevice < this->playbackDeviceCount; ++iDevice) {
						if (ImGui::Selectable( this->pPlaybackDeviceInfos[iDevice].name)){
							this->playbackDeviceId=this->pPlaybackDeviceInfos[iDevice].id;
							this->updateAudioDevices();
						}
					}
					ImGui::EndCombo();
				}
				ImGui::Unindent();
			if (audioPhoneLineUsed) ImGui::EndDisabled();
		}
};

#endif