#ifndef AUDIOIO_H
#define AUDIOIO_H

#include "imgui.h"
#include "miniaudio/miniaudio.h"

#include "Parameters.h"
#include "io/NotificationServer.h"

#include "circuit/clocks.h"

#include "circuit/AudioInterface.h"

#include <cstdlib>
#include <climits>
#include <atomic>

#include "modules/RTCNetworkModules.h"

class DefaultAudioOutput: public AudioOutput{
	public:
		DefaultAudioOutput(ma_device* pDevice,unsigned long bufLength):pAudioDevice(pDevice),bufferLength(bufLength){
			this->deviceConfig = ma_device_config_init(ma_device_type_playback);
			this->deviceConfig.playback.format   = ma_format_f32;
			this->deviceConfig.playback.channels = 1;
			this->deviceConfig.sampleRate        = 0;//48000;
			this->deviceConfig.noFixedSizedCallback=true;
			this->deviceConfig.periodSizeInFrames = 512;
			this->deviceConfig.wasapi.noAutoConvertSRC = true;
			
			ma_pcm_rb_init(ma_format_f32, 1, bufLength, NULL, NULL, &(this->rb));
		}
		
		~DefaultAudioOutput(){
			ma_pcm_rb_uninit(&(this->rb));
		}
		
		void AudioIn(float speaker, float handset, float buzzer) override final{
			if (ma_pcm_rb_available_write(&(this->rb))!=0){
				ma_uint32 framesToWrite=1;
				void* pMappedBuffer;
				ma_pcm_rb_acquire_write(&(this->rb), &framesToWrite, &pMappedBuffer);
				*((float*)pMappedBuffer)=speaker*this->speakerVolume.load(std::memory_order_relaxed)+
										 handset*this->handsetVolume.load(std::memory_order_relaxed)+
										 buzzer*this->buzzerVolume.load(std::memory_order_relaxed);
				ma_pcm_rb_commit_write(&(this->rb), 1);
			}
		}
		
		void setVolumeLog(float v){
			this->volume.store((exp(v/100.)-1)/(M_E-1),std::memory_order_relaxed);
		}
		
		void setSpeakerVolumeLog(float v){
			this->speakerVolume.store((exp(v/100.)-1)/(M_E-1),std::memory_order_relaxed);
		}
		
		void setHandsetVolumeLog(float v){
			this->handsetVolume.store((exp(v/100.)-1)/(M_E-1),std::memory_order_relaxed);
		}
		
		void setBuzzerVolumeLog(float v){
			this->buzzerVolume.store((exp(v/100.)-1)/(M_E-1),std::memory_order_relaxed);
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
			return this->bufferLength;
		}
		ma_uint32 AudioIO(float* pInput, float* pOutput, ma_uint32 frameCount){
			ma_uint32 frames=ma_pcm_rb_available_read(&(this->rb));
			ma_uint32 framesRemaining;
			if (frames>=frameCount){
				framesRemaining=frames-frameCount;
				frames=frameCount;
			}
			else framesRemaining=0;
			//else printf("fc %u\n",frameCount-frames);
			ma_uint32 frameIndex=0;
			void* pMappedBuffer;
			while (frames!=frameIndex){
				ma_uint32 framesToRead=frames-frameIndex;
				ma_pcm_rb_acquire_read(&(this->rb), &framesToRead, &pMappedBuffer);
				ma_mix_pcm_frames_f32(&(pOutput[frameIndex]), (const float*)pMappedBuffer, framesToRead,1,this->volume.load(std::memory_order_relaxed));
				frameIndex+=framesToRead;
				ma_pcm_rb_commit_read(&(this->rb), framesToRead);
			}
			return framesRemaining;
		}
		
	private:
		ma_device* pAudioDevice;
		
		ma_device_config deviceConfig;
		
		unsigned long bufferLength;
		ma_pcm_rb rb;
		std::atomic<float> volume=1.;//unused now / master volume
		std::atomic<float> speakerVolume=1.;
		std::atomic<float> handsetVolume=1.;
		std::atomic<float> buzzerVolume=1.;
};

class DefaultAudioModule: public DefaultAudioOutput{
	public:
		using DefaultAudioOutput::DefaultAudioOutput;
		
		void widget(){
			if (ImGui::TreeNode("Buzzer")){
				ImGui::Text("Volume:");
				ImGui::Indent();
				if (ImGui::SliderFloat("##buzzer_volume", &(this->buzzerVolumePercentage), 0., 100., "%.1f%%")) this->setBuzzerVolumeLog(this->buzzerVolumePercentage);
				ImGui::Unindent();
				ImGui::Checkbox("Afficher une notification lorsque le minitel bip##buzzer",&(this->buzzerNotify));
				ImGui::TreePop();
			}
			
			if (ImGui::TreeNode("Haut-parleur")){
				ImGui::Text("Volume:");
				ImGui::Indent();
				if (ImGui::SliderFloat("##speaker_volume", &(this->speakerVolumePercentage), 0., 100., "%.1f%%")) this->setSpeakerVolumeLog(this->speakerVolumePercentage);
				ImGui::Unindent();
				ImGui::TreePop();
			}
			
			if (ImGui::TreeNode("Combiné téléphonique")){
				ImGui::Text("Volume:");
				ImGui::Indent();
				if (ImGui::SliderFloat("##handset_volume", &(this->handsetVolumePercentage), 0., 100., "%.1f%%")) this->setHandsetVolumeLog(this->handsetVolumePercentage);
				ImGui::Unindent();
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
				this->setBuzzerVolumeLog(this->buzzerVolumePercentage);
			}
			
			//Speaker
			subconfig=cJSON_GetObjectItemCaseSensitive(config,"Speaker");
			c_param=cJSON_GetObjectItemCaseSensitive(subconfig,"volume");
			if (cJSON_IsNumber(c_param)){
				this->speakerVolumePercentage=c_param->valuedouble;
				this->setSpeakerVolumeLog(this->speakerVolumePercentage);
			}
			
			//Handset
			subconfig=cJSON_GetObjectItemCaseSensitive(config,"Handset");
			c_param=cJSON_GetObjectItemCaseSensitive(subconfig,"volume");
			if (cJSON_IsNumber(c_param)){
				this->handsetVolumePercentage=c_param->valuedouble;
				this->setHandsetVolumeLog(this->speakerVolumePercentage);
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
			subconfig=cJSON_AddObjectToObject(config,"Handset");
			if (subconfig!=NULL){
				cJSON_AddNumberToObject(subconfig,"volume",this->handsetVolumePercentage);
			}
		}
	private:
		float buzzerVolumePercentage=100;
		float speakerVolumePercentage=100;
		float handsetVolumePercentage=100;
		bool buzzerNotify=true;
};

class AudioIO{
	public:
		DefaultAudioModule defaultAudio=DefaultAudioModule(&audioDevice,1024);
		RTCAudioModule RTCAudio=RTCAudioModule(&audioDevice,1024);
		
		AudioIO(){
			this->defaultAudio.initDevice(this,this->default_audio_thread_callback);
			//this->pCLKS==NULL
		}
		void Uninit(){
			ma_device_uninit(&this->audioDevice);
			if (this->pCLKs!=NULL) this->pCLKs->requestSamples(ULONG_MAX,ULONG_MAX);
		}
		
		void setClock(Clocks* clk){
			this->pCLKs=clk;
			this->pCLKs->setAudioSampleRate(this->audioDevice.sampleRate);
			printf("Sync emulator to default audio output @%iHz\n",this->audioDevice.sampleRate);
		}
		
		void resetAudioThread(){
			if (this->RTCSelected){
				getNotificationServer()->notify("La sortie audio n'a pas répondu à temps.\nDésactivation forcée de l'interface audio.",ImVec4(1,0,0,1));
				this->switchToDefault();
			}
			else{
				ma_device_state s=ma_device_get_state(&(this->audioDevice));
				if (s!=ma_device_state_started&&s!=ma_device_state_starting){
					this->switchToDefault();
				}
			}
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
		ma_device audioDevice;//={0};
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