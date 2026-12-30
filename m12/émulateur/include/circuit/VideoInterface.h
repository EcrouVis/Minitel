#ifndef VIDEO_INTERFACE_H
#define VIDEO_INTERFACE_H
class VideoOutput{
	public:
		virtual unsigned char* VideoChangeIn(unsigned char* v)=0;
		virtual void PowerChangeIn(bool b)=0;
};
#endif