#ifndef AUDIOIO_H
#define AUDIOIO_H

#include "imgui.h"
#include "miniaudio/miniaudio.h"

#include "Parameters.h"
#include "io/NotificationServer.h"

#include "circuit/clocks.h"

#include "circuit/AudioBuffer.h"
#include "circuit/SpeakerFilter.h"
#include "circuit/BuzzerFilter.h"

#include <cstdlib>
#include <atomic>

#include "modules/RTCNetworkModules.h"

class DefaultAudioOuput{
	public:
		DefaultAudioOuput(ma_device* pDevice):pAudioDevice(pDevice){
			this->deviceConfig = ma_device_config_init(ma_device_type_playback);
			this->deviceConfig.playback.format   = ma_format_f32;
			this->deviceConfig.playback.channels = 1;
			this->deviceConfig.sampleRate        = 0;//48000;
			this->deviceConfig.noFixedSizedCallback=true;
			this->deviceConfig.periodSizeInFrames = 512;
			this->deviceConfig.wasapi.noAutoConvertSRC = true;
		}
		
		bool initDevice(void* audio_thread_context, void (*audio_thread_callback)(ma_device*, void*, const void*, ma_uint32)){
			
			this->deviceConfig.dataCallback=audio_thread_callback;
			this->deviceConfig.pUserData=audio_thread_context;
			
			if (ma_device_init(NULL, &this->deviceConfig, this->pAudioDevice) != MA_SUCCESS) {
				printf("Failed to open playback device.\n");
				exit(-1);
			}
			if (ma_device_start(this->pAudioDevice) != MA_SUCCESS) {
				printf("Failed to start playback device.\n");
				ma_device_uninit(this->pAudioDevice);
				exit(-1);
			}
			
			return true;
		}
		
		void uninitDevice(){
			if (ma_device_get_state(this->pAudioDevice)!=ma_device_state_uninitialized) ma_device_uninit(this->pAudioDevice);
		}
		
		ma_uint32 getBufferLength(){
			ma_uint32 r=512;
			if (this->audioBuffer!=NULL){
				r=this->audioBuffer->bufferLength;
			}
			return r;
		}
		ma_uint32 AudioIO(float* pInput, float* pOutput, ma_uint32 frameCount){
			ma_uint32 r=512;
			if (this->audioBuffer!=NULL){
				r=this->audioBuffer->AudioOut((float*)pOutput,frameCount);
			}
			return r;
		}
		
	protected:
		SpeakerFilter* speakerFilter=NULL;
		BuzzerFilter* buzzerFilter=NULL;
		AudioBuffer* audioBuffer=NULL;
		
	private:
		ma_device* pAudioDevice;
		
		ma_device_config deviceConfig;
};

class DefaultAudioModule: public DefaultAudioOuput{
	public:
		using DefaultAudioOuput::DefaultAudioOuput;
		
		void widget(){
			if (ImGui::TreeNode("Buzzer")){
				if (this->buzzerFilter!=NULL){
					ImGui::Text("Volume:");
					ImGui::Indent();
					if (ImGui::SliderFloat("##buzzer_volume", &(this->buzzerVolumePercentage), 0., 100., "%.1f%%")) this->buzzerFilter->setVolumeLog(this->buzzerVolumePercentage);
					ImGui::Unindent();
				}
				ImGui::Checkbox("Afficher une notification lorsque le minitel bip##buzzer",&(this->buzzerNotify));
				ImGui::TreePop();
			}
			
			if (ImGui::TreeNode("Haut-parleur")){
				if (this->speakerFilter!=NULL){
					ImGui::Text("Volume:");
					ImGui::Indent();
					if (ImGui::SliderFloat("##speaker_volume", &(this->speakerVolumePercentage), 0., 100., "%.1f%%")) this->speakerFilter->setVolumeLog(this->speakerVolumePercentage);
					ImGui::Unindent();
				}
				ImGui::TreePop();
			}
			
			if (ImGui::TreeNode("Combiné téléphonique")){
				ImGui::TextDisabled("Le microphone n'est pas implémenté");
				ImGui::TreePop();
			}
		}
		
		void buzzerSignal(){
			constexpr char msg[]="<Buzzer>";
			if (this->buzzerNotify) getNotificationServer()->notify(msg,ImVec4(1,0.5,0,1));
		}
		
		void importConfig(cJSON* config){
			cJSON* subconfig=cJSON_GetObjectItemCaseSensitive(config,"Buzzer");
			cJSON* c_param=cJSON_GetObjectItemCaseSensitive(subconfig,"notification");
			if (cJSON_IsBool(c_param)){
				this->buzzerNotify=cJSON_IsTrue(c_param);
			}
			c_param=cJSON_GetObjectItemCaseSensitive(subconfig,"volume");
			if (cJSON_IsNumber(c_param)){
				this->buzzerVolumePercentage=c_param->valuedouble;
				if (this->buzzerFilter!=NULL) this->buzzerFilter->setVolumeLog(this->buzzerVolumePercentage);
			}
			
			//Speaker
			subconfig=cJSON_GetObjectItemCaseSensitive(config,"Speaker");
			c_param=cJSON_GetObjectItemCaseSensitive(subconfig,"volume");
			if (cJSON_IsNumber(c_param)){
				this->speakerVolumePercentage=c_param->valuedouble;
				if (this->speakerFilter!=NULL) this->speakerFilter->setVolumeLog(this->speakerVolumePercentage);
			}
		}
		
		void exportConfig(cJSON* config){
			cJSON* subconfig=cJSON_AddObjectToObject(config,"Buzzer");
			if (subconfig!=NULL){
				cJSON_AddBoolToObject(subconfig,"notification",this->buzzerNotify);
				cJSON_AddNumberToObject(subconfig,"volume",this->buzzerVolumePercentage);
			}
			subconfig=cJSON_AddObjectToObject(config,"Speaker");
			if (subconfig!=NULL){
				cJSON_AddNumberToObject(subconfig,"volume",this->speakerVolumePercentage);
			}
		}
		
		void setSpeakerFilter(SpeakerFilter* spkf){
			this->speakerFilter=spkf;
			this->speakerFilter->setVolumeLog(this->speakerVolumePercentage);
		}
		
		void setBuzzerFilter(BuzzerFilter* bzf){
			this->buzzerFilter=bzf;
			this->buzzerFilter->setVolumeLog(this->buzzerVolumePercentage);
		}
		
		void setAudioBuffer(AudioBuffer* ab){
			this->audioBuffer=ab;
		}
	private:
		float buzzerVolumePercentage=100;
		float speakerVolumePercentage=100;
		bool buzzerNotify=true;
};

class AudioIO{
	private:
		ma_device audioDevice;
	public:
		DefaultAudioModule defaultAudio=DefaultAudioModule(&audioDevice);
		RTCAudioModule RTCAudio=RTCAudioModule(&audioDevice,1024);
		
		AudioIO(){
			this->switchToDefault();
		}
		
		void setClock(Clocks* clk){
			this->pCLKs=clk;
			this->pCLKs->setAudioSampleRate(this->audioDevice.sampleRate);
			printf("Sync emulator to default audio output @%iHz\n",this->audioDevice.sampleRate);
		}
		
		void resetAudioThread(){
			if (this->RTCSelected) getNotificationServer()->notify("La sortie audio n'a pas répondu à temps.\nDésactivation forcée de l'interface audio.",ImVec4(1,0,0,1));
			this->switchToDefault();
		}
		
		void checkRTCState(){
			if (this->RTCSelected){
				if (!this->RTCAudio.isActive()){
					this->switchToDefault();
				}
			}
			else{
				if (this->RTCAudio.isActive()){
					this->switchToRTC();
				}
			}
		}
		
		void BufferWidget(){
			unsigned long maxSamples=0;
			if (ma_device_get_state(&(this->audioDevice))==ma_device_state_started&&!this->RTCSelected){
				ImGui::Text("Tampon audio (échantillons restants après lecture):");
				maxSamples=this->defaultAudio.getBufferLength();
			}
			if (ma_device_get_state(&(this->audioDevice))==ma_device_state_started&&this->RTCSelected){
				ImGui::Text("Tampon ligne télphonique (échantillons restants après lecture):");
				maxSamples=this->RTCAudio.getBufferLength();
			}
			ImGui::PlotLines("##audio_buffer", this->samplesRemaining, sizeof(this->samplesRemaining)/sizeof(this->samplesRemaining[0]),0,NULL,0,(float)maxSamples, ImVec2(-1, 80.0f));
		}
		
	private:
		Clocks* pCLKs=NULL;
		
		bool RTCSelected=false;
		
		float samplesRemaining[UCHAR_MAX];
		unsigned char samplesRemainingIndex;
		
		void switchToDefault(){
			this->RTCAudio.uninitDevice();
			this->defaultAudio.initDevice(this,this->default_audio_thread_callback);
			if (this->pCLKs!=NULL){
				this->pCLKs->setAudioSampleRate(this->audioDevice.sampleRate);
				printf("Sync emulator to default audio output @%iHz\n",this->audioDevice.sampleRate);
			}
			this->RTCSelected=false;
		}
		
		void switchToRTC(){
			this->defaultAudio.uninitDevice();
			if (this->RTCAudio.initDevice(this,this->rtc_audio_thread_callback)){
				if (this->pCLKs!=NULL){
					this->pCLKs->setAudioSampleRate(this->audioDevice.sampleRate);
					printf("Sync emulator to RTC audio IO @%iHz\n",this->audioDevice.sampleRate);
				}
			}
			else this->switchToDefault();
			this->RTCSelected=true;
		}
		
		static void default_audio_thread_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount){//playback
			AudioIO* AIO=(AudioIO*)pDevice->pUserData;
			
			AIO->samplesRemaining[AIO->samplesRemainingIndex++]=(float)AIO->defaultAudio.AudioIO((float*)pInput,(float*)pOutput,frameCount);
			
			if (AIO->pCLKs!=NULL){
				AIO->pCLKs->requestSamples(frameCount,AIO->defaultAudio.getBufferLength());
			}
		}
		
		static void rtc_audio_thread_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount){//duplex
			AudioIO* AIO=(AudioIO*)pDevice->pUserData;
			
			AIO->samplesRemaining[AIO->samplesRemainingIndex++]=(float)AIO->RTCAudio.AudioIO((float*)pInput,(float*)pOutput,frameCount);
			
			if (AIO->pCLKs!=NULL){
				AIO->pCLKs->requestSamples(frameCount,AIO->RTCAudio.getBufferLength());
			}
		}
};

#endif