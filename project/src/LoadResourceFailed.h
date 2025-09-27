#pragma	once
#include <stdexcept>

class LoadResourceFailed : public std::runtime_error
{
public:
	LoadResourceFailed( const std::string& message ) : runtime_error( message.c_str( ) )
	{
	}

#pragma warning(push)
#pragma warning(disable: 4244)
	LoadResourceFailed( const std::wstring& message ) : LoadResourceFailed( std::string{ message.begin( ), message.end( ) } )
	{
	}
#pragma warning(pop)
};