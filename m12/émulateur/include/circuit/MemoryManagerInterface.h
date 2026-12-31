#ifndef MEMORY_MANAGER_INTERFACE_H
#define MEMORY_MANAGER_INTERFACE_H
class MemoryManager{
	public:
		virtual void loadMemory(unsigned char* m)=0;
		virtual void saveMemory(unsigned char* m){
		}
};
#endif