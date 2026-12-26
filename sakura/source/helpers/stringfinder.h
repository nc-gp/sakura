#ifndef _STRINGFINDER_
#define _STRINGFINDER_
//==========================================
class StringFinder
{
public:
	void clear();
	void add(const char* the_string, int the_number);
	void erase( const char* str );

	
	bool find(const char* str);
	int          num = 0;
	const char*  str = nullptr;

	// iteration. use with for(;;)
	void it_start  ();
	bool it_running();
	void it_next   ();

private:
	void* data = nullptr;

public:
	StringFinder();
	~StringFinder();
};
#endif