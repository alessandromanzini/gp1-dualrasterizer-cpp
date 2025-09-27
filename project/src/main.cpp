#include "pch.h"

#if defined(_DEBUG)
	#include "vld.h"
#endif

#undef main
#include "Renderer.h"
#include "sstream"

using namespace dae;

bool g_DisplayFPS{ false };
std::string g_SamplingModeMap[] = { "POINT", "LINEAR", "ANISOTROPIC" };
std::string g_CullModeMap[] = { "NONE", "FRONT", "BACK" };
std::string g_ShadingModeMap[] = { "OA", "DIFFUSE", "SPECULAR", "COMBINED" };

std::string bool2string( bool b )
{
	return b ? "ON" : "OFF";
}

void SharedLog( const std::stringstream& stream )
{
	std::cout << "\033[33m" << "**(SHARED) -> " << stream.str( ) << "\033[0m";
}

void HardwareLog( const std::stringstream& stream )
{
	std::cout << "\033[36m" << "**(HARDWARE) -> " << stream.str( ) << "\033[0m";
}

void SoftwareLog( const std::stringstream& stream )
{
	std::cout << "\033[35m" << "**(SOFTWARE) -> " << stream.str( ) << "\033[0m";
}

void HelpLog( )
{
	std::cout << "\n2GD10 Manzini Alessandro - Greetings professor Falken.\n"
		<< "My DualRasterizer project features the exam's requirements and a couple of extras.\nI implemented transparency in the Software Rasterizer as well as Clipping. The key bindings are as follows:\n\n";
	std::cout << "\033[33m" << "[Key Bindings - SHARED]"
		<< "\n\t[F1]  Toggle Rasterizer Mode( HARDWARE / SOFTWARE )"
		<< "\n\t[F2]  Toggle Vehicle Rotation( ON / OFF )"
		<< "\n\t[F3]  Toggle FireFX( ON / OFF )"
		<< "\n\t[F9]  Cycle CullMode( BACK / FRONT / NONE )"
		<< "\n\t[F10] Toggle Uniform ClearColor( ON / OFF )"
		<< "\n\t[F11] Toggle Print FPS( ON / OFF )"
		<< "\n\t[BACKSPACE] Clear Console";

	std::cout << "\033[36m" << "\n\n[Key Bindings - HARDWARE]"
		<< "\n\t[F4] Cycle Sampler State( POINT / LINEAR / ANISOTROPIC )";

	std::cout << "\033[35m" << "\n\n[Key Bindings - SOFTWARE]"
		<< "\n\t[F5] Cycle Shading Mode( COMBINED / OBSERVED_AREA / DIFFUSE / SPECULAR )"
		<< "\n\t[F6] Toggle NormalMap( ON / OFF )"
		<< "\n\t[F7] Toggle DepthBuffer Visualization( ON / OFF )"
		<< "\n\t[F8] Toggle BoundingBox Visualization( ON / OFF )"
		<< "\n\t[C]  Toggle Mesh Clipping ( ON / OFF )" << "\033[0m" << std::endl << std::endl;
}

void ShutDown(SDL_Window* pWindow)
{
	SDL_DestroyWindow(pWindow);
	SDL_Quit();
}

int main(int argc, char* args[])
{
	//Unreferenced parameters
	(void)argc;
	(void)args;

	//Create window + surfaces
	SDL_Init(SDL_INIT_VIDEO);

	const uint32_t width = 640;
	const uint32_t height = 480;

	SDL_Window* pWindow = SDL_CreateWindow(
		"DualRasterizer - Alessandro Manzini 2GD10",
		SDL_WINDOWPOS_UNDEFINED,
		SDL_WINDOWPOS_UNDEFINED,
		width, height, 0);

	if (!pWindow)
		return 1;

	//Initialize "framework"
	const auto pTimer = new Timer();
	const auto pRenderer = new Renderer(pWindow);

	std::stringstream logStream{};

	//Start loop
	pTimer->Start();
	HelpLog( );
	float printTimer = 0.f;
	bool isLooping = pRenderer->GetIsInitialized( ); // Stop the loop if the renderer failed to initialize
	while (isLooping)
	{
		//--------- Get input events ---------
		SDL_Event e;
		while (SDL_PollEvent(&e))
		{
			switch (e.type)
			{
			case SDL_QUIT:
				isLooping = false;
				break;
			case SDL_KEYUP:
				// Clear log stream
				logStream.str( "" );
				
				// SHARED BINDINGS
				if ( e.key.keysym.scancode == SDL_SCANCODE_F1 )
				{
					pRenderer->ToggleRasterizer( );
					logStream << "Active Rasterizer to " << "\033[1m" << ( pRenderer->GetDualToggle( ) ? "SOFTWARE" : "HARDWARE" ) << "\033[0m" << std::endl;
					SharedLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F2 )
				{
					pRenderer->ToggleRotation( );
					logStream << "Mesh Rotation to " << "\033[1m" << bool2string(pRenderer->GetMeshRotation( )) << "\033[0m" << std::endl;
					SharedLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F3 )
				{
					pRenderer->ToggleShowFireFX( );
					logStream << "Show FireFX to " << "\033[1m" << bool2string( pRenderer->GetShowFireFX( ) ) << std::endl;
					SharedLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F9 ||
						  e.key.keysym.scancode == SDL_SCANCODE_Y )
				{
					pRenderer->ToggleCullMode( );
					logStream << "Cull Mode to " << "\033[1m" << g_CullModeMap[static_cast<int>( pRenderer->GetCullMode( ) ) - 1] << "\033[0m" << std::endl;
					SharedLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F10 ||
						  e.key.keysym.scancode == SDL_SCANCODE_U )
				{
					pRenderer->ToggleUniformColor( );
					logStream << "Uniform Background Color to " << "\033[1m" << bool2string(pRenderer->GetUniformColor( ) )<< "\033[0m" << std::endl;
					SharedLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F11 ||
						  e.key.keysym.scancode == SDL_SCANCODE_F )
				{
					g_DisplayFPS = !g_DisplayFPS;
					logStream << "Display FPS to " << "\033[1m" << g_DisplayFPS << "\033[0m" << std::endl;
					SharedLog( logStream );
				}

				// HARDWARE BINDINGS
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F4 )
				{
					auto handle = pRenderer->GetHRHandle( );
					handle.ToggleSamplerType( );
					logStream << "Sampling Mode to " << "\033[1m" << g_SamplingModeMap[handle.GetSamplerType()] << std::endl;
					HardwareLog( logStream );
				}

				// SOFTWARE BINDINGS
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F5 )
				{
					auto handle = pRenderer->GetSRHandle( );
					handle.CycleShadingMode( );
					logStream << "Shading Mode to " << "\033[1m" << g_ShadingModeMap[static_cast<int>(handle.GetShadingMode( ))] << std::endl;
					SoftwareLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F6 )
				{
					auto handle = pRenderer->GetSRHandle( );
					handle.ToggleShowNormalMap( );
					logStream << "Use Normal Map to " << "\033[1m" << bool2string( handle.GetShowNormalMap()) << std::endl;
					SoftwareLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F7 )
				{
					auto handle = pRenderer->GetSRHandle( );
					handle.ToggleShowDepthBuffer( );
					logStream << "Display Depth Buffer to " << "\033[1m" << bool2string(handle.GetShowDepthBuffer() ) << std::endl;
					SoftwareLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F8 )
				{
					auto handle = pRenderer->GetSRHandle( );
					handle.ToggleShowBoundingBox( );
					logStream << "Display BoundingBox to " << "\033[1m" << bool2string( handle.GetShowBoundingBox( ) ) << std::endl;
					SoftwareLog( logStream );
				}
				else if ( e.key.keysym.scancode == SDL_SCANCODE_F12 ||
						  e.key.keysym.scancode == SDL_SCANCODE_C )
				{
					auto handle = pRenderer->GetSRHandle( );
					handle.ToggleClipping( );
					logStream << "Mesh Clipping to " << "\033[1m" << bool2string( handle.GetClipping( ) ) << std::endl;
					SoftwareLog( logStream );
				}

				// CLI
				else if ( e.key.keysym.scancode == SDL_SCANCODE_BACKSPACE )
				{
					std::system( "cls" );
					HelpLog( );
				}
				break;
			default: ;
			}
		}

		//--------- Update ---------
		pRenderer->Update(pTimer);

		//--------- Render ---------
		pRenderer->Render();

		//--------- Timer ---------
		pTimer->Update();
		printTimer += pTimer->GetElapsed();
		if ( g_DisplayFPS && printTimer >= 1.f )
		{
			printTimer = 0.f;
			std::cout << "dFPS: " << pTimer->GetdFPS() << std::endl;
		}
	}
	pTimer->Stop();

	//Shutdown "framework"
	delete pRenderer;
	delete pTimer;

	ShutDown(pWindow);
	std::cout << std::endl;
	return 0;
}