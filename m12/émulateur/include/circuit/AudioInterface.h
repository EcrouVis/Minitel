#ifndef AUDIO_INTERFACE_H
#define AUDIO_INTERFACE_H
class AudioOutput{
	public:
		virtual void AudioIn(float speaker, float handset, float buzzer)=0;
};
#endif