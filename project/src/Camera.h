#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>
#include <math.h>
#include "Timer.h"

namespace dae
{
	struct Camera
	{
		Camera( ) = default;

		Camera( const Vector3& _origin, float _fovAngle ) :
			m_Origin{ _origin },
			m_FovAngle{ _fovAngle }
		{
		}

		void Initialize( float _fovAngle = 90.f, Vector3 _origin = { 0.f, 0.f, 0.f }, float _aspectRatio = 1.f )
		{
			m_AspectRatio = _aspectRatio;
			m_FovAngle = _fovAngle;
			FovChanged( );

			m_Origin = _origin;
		}

		Matrix GetProjectionMatrix( ) const
		{
			return m_ProjectionMatrix;
		}

		Matrix GetViewMatrix( ) const
		{
			return m_ViewMatrix;
		}

		Vector3 GetOrigin( ) const
		{
			return m_Origin;
		}

		void SetPlanes( float nearPlane, float farPlane )
		{
			m_NearPlane = nearPlane;
			m_FarPlane = farPlane;
		}

		void Update( const Timer* pTimer )
		{
			const float deltaTime = pTimer->GetElapsed( );

			// Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState( nullptr );
			ProcessKeyboardInput( pKeyboardState, deltaTime );

			// Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState( &mouseX, &mouseY );
			const bool leftButtonPressed = mouseState & SDL_BUTTON( SDL_BUTTON_LEFT );
			const bool rightButtonPressed = mouseState & SDL_BUTTON( SDL_BUTTON_RIGHT );
			if ( mouseX || mouseY )
			{
				// Only process mouse input if the mouse position has changed.
				// Since the rotation matrix calculation is expensive, we only want to do it when necessary.
				ProcessMouseInput( mouseX, mouseY, leftButtonPressed, rightButtonPressed, deltaTime );
			}

			// Update Matrices
			CalculateViewMatrix( );
		}

		void FovChanged( )
		{
			m_Fov = tanf( ( m_FovAngle * TO_RADIANS ) / 2.f );
			CalculateProjectionMatrix( );
		}

	private:
		const float MOVEMENT_SPEED{ 10.f };
		const float CAMERA_ROTATION_SPEED{ 5.f };
		const float SPEED_BOOST_MULTIPLIER{ 3.5f };
		const int8_t INVERT_CAMERA_AXIS{ 1 };

		Vector3 m_Origin{};
		float m_FovAngle{ 90.f };
		float m_Fov{};
		float m_AspectRatio{ 1.f };

		float m_NearPlane{ 1.f };
		float m_FarPlane{ 100.f };

		Vector3 m_Forward{ Vector3::UnitZ };
		Vector3 m_Up{ Vector3::UnitY };
		Vector3 m_Right{ Vector3::UnitX };

		float m_TotalPitch{};
		float m_TotalYaw{};

		bool m_SpeedBoost{};

		Matrix m_InvViewMatrix{};
		Matrix m_ViewMatrix{};
		Matrix m_ProjectionMatrix{};

		void CalculateViewMatrix( )
		{
			//ONB => invViewMatrix
			//Inverse(ONB) => ViewMatrix

			m_InvViewMatrix = Matrix::CreateLookAtLH( m_Origin, m_Forward, m_Up, m_Right );
			m_ViewMatrix = Matrix::Inverse( m_InvViewMatrix );

			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixlookatlh
		}

		void CalculateProjectionMatrix( )
		{
			m_ProjectionMatrix = Matrix::CreatePerspectiveFovLH( m_Fov, m_AspectRatio, m_NearPlane, m_FarPlane );

			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixperspectivefovlh
		}

		void ApplyCameraRotations( )
		{
			Matrix rotationMatrix{ Matrix::CreateRotationX( m_TotalPitch ) * Matrix::CreateRotationY( m_TotalYaw ) };

			// Define forward as the rotation of the z-axis, normalized
			m_Forward = rotationMatrix.TransformVector( Vector3::UnitZ );
			m_Forward.Normalize( );

			// Define right and up from the forward vector and normalize them
			m_Right = Vector3::Cross( Vector3::UnitY, m_Forward );
			m_Right.Normalize( );
			m_Up = Vector3::Cross( m_Forward, m_Right );
			m_Up.Normalized( );
		}

		inline void ProcessKeyboardInput( const uint8_t* pKeyboardState, float deltaTime )
		{
			const float speed{ deltaTime * MOVEMENT_SPEED };
			Vector3 deltaOrigin{};

			if ( pKeyboardState[SDL_SCANCODE_W] )
			{
				deltaOrigin = m_Forward * speed;
			}
			if ( pKeyboardState[SDL_SCANCODE_A] )
			{
				deltaOrigin = -m_Right * speed;
			}
			if ( pKeyboardState[SDL_SCANCODE_S] )
			{
				deltaOrigin = -m_Forward * speed;
			}
			if ( pKeyboardState[SDL_SCANCODE_D] )
			{
				deltaOrigin = m_Right * speed;
			}
			if ( pKeyboardState[SDL_SCANCODE_E] )
			{
				deltaOrigin = Vector3::UnitY * speed;
			}
			if ( pKeyboardState[SDL_SCANCODE_Q] )
			{
				deltaOrigin = -Vector3::UnitY * speed;
			}

			m_SpeedBoost = pKeyboardState[SDL_SCANCODE_LSHIFT];

			MoveCamera( deltaOrigin );
		}

		inline void ProcessMouseInput( int mouseX, int mouseY, bool lclick, bool rclick, float deltaTime )
		{
			const float cameraSpeed{ 1/1000.f * CAMERA_ROTATION_SPEED * INVERT_CAMERA_AXIS };
			const float movementSpeed{ 1 / 1000.f * MOVEMENT_SPEED };

			float x{ static_cast<float>( mouseX ) };
			float y{ static_cast<float>( mouseY ) };

			if ( lclick && rclick )
			{
				MoveCamera( -Vector3::UnitY * movementSpeed * y * 2.f );
			}
			else if ( lclick )
			{
				Vector2 deltaYaw{ x, 0 };
				RotateView( deltaYaw * cameraSpeed );
				MoveCamera( -m_Forward * y * movementSpeed * 5.f );
			}
			else if ( rclick )
			{
				Vector2 deltaRotate{ x, y };
				RotateView( deltaRotate * cameraSpeed );
				std::cout << "Mouse X: " << x << " Mouse Y: " << y << std::endl;
			}
		}

		void RotateView( const Vector2& delta )
		{
			m_TotalYaw += delta.x;
			m_TotalPitch -= delta.y;

			ApplyCameraRotations( );
		}

		void MoveCamera( const Vector3& delta )
		{
			m_Origin += delta * (m_SpeedBoost ? SPEED_BOOST_MULTIPLIER : 1.f);
		}
	};
}
