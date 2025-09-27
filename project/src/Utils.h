#pragma once
#include <fstream>
#include "Math.h"

#include "Mesh.h"

namespace dae
{
	namespace Utils
	{
#pragma region GeometryUtility
		struct BoundingBox
		{
			BoundingBox( const Vertex_Out& v0, const Vertex_Out& v1, const Vertex_Out& v2 )
				: BoundingBox( &v0 )
			{
			}

			BoundingBox( const Vertex_Out* vs )
				: minX{ (int) std::floorf( std::min( vs[0].position.x, std::min( vs[1].position.x, vs[2].position.x ) ) ) }
				, maxX{ (int) std::ceilf( std::max( vs[0].position.x, std::max( vs[1].position.x, vs[2].position.x ) ) ) }
				, minY{ (int) std::floorf( std::min( vs[0].position.y, std::min( vs[1].position.y, vs[2].position.y ) ) ) }
				, maxY{ (int) std::ceilf( std::max( vs[0].position.y, std::max( vs[1].position.y, vs[2].position.y ) ) ) }
			{
			}

			int minX, maxX;
			int minY, maxY;

			int GetMinXOrZero( ) const
			{
				return std::max( 0, minX );
			}

			int GetMinYOrZero( ) const
			{
				return std::max( 0, minY );
			}

			int GetMaxXOrWidth( int width ) const
			{
				return std::min( width, maxX );
			}

			int GetMaxYOrHeight( int height ) const
			{
				return std::min( height, maxY );
			}

			int Width( ) const
			{
				return maxX - minX;
			}

			int Height( ) const
			{
				return maxY - minY;
			}
		};

		struct WeightInfo
		{
			float w0, w1, w2;
			float w_inter;

			constexpr float Normalize( )
			{
				const float sum{ ( w0 + w1 + w2 ) };
				const float rsum{ 1.f / sum };

				w0 *= rsum;
				w1 *= rsum;
				w2 *= rsum;

				// return will be skipped if not used
				return sum / 2.f;
			}

			constexpr void Interpolate( const Vertex_Out* vs )
			{
				w0 *= vs[0].position.w;
				w1 *= vs[1].position.w;
				w2 *= vs[2].position.w;

				w_inter = 1.f / ( w0 + w1 + w2 );
			}

			Vector4 InterpolatePosition( const Vertex_Out* vs ) const
			{
				return dae::Vector4{ vs[0].position * w0 + vs[1].position * w1 + vs[2].position * w2 } *w_inter;
			}

			Vector2 InterpolateUV( const Vertex_Out* vs ) const
			{
				return Vector2{ w0 * vs[0].uv + w1 * vs[1].uv + w2 * vs[2].uv } *w_inter;
			}

			Vector3 InterpolateNormal( const Vertex_Out* vs ) const
			{
				return Vector3{ w0 * vs[0].normal + w1 * vs[1].normal + w2 * vs[2].normal } *w_inter;
			}

			Vector3 InterpolateTangent( const Vertex_Out* vs ) const
			{
				return Vector3{ w0 * vs[0].tangent + w1 * vs[1].tangent + w2 * vs[2].tangent } *w_inter;
			}

			Vector3 InterpolateViewDirection( const Vertex_Out* vs ) const
			{
				return Vector3{ w0 * vs[0].viewDirection + w1 * vs[1].viewDirection + w2 * vs[2].viewDirection } *w_inter;
			}
		};

		template <typename T>
		static T Lerp( const T& a, const T& b, float t )
		{
			return a + ( b - a ) * t;
		}

		static float PercentageOfInterpolation( float cap, float a, float b )
		{
			return ( cap - a ) / ( b - a );
		}

		static bool IsPointInsideEdge( const Vertex_Out& v_start, const Vertex_Out& v_end, const dae::Vector2& P, float& weight )
		{
			const Vector2 p{ v_start.position.GetXY( ), P };
			const Vector2 e{ v_start.position.GetXY( ), v_end.position.GetXY( ) };
			weight = Vector2::Cross( e, p );
			return ( weight > 0 );
		}

		static int IsPointInsideEdge( Vertex_Out vertices[], const dae::Vector2& P, WeightInfo& weightInfo )
		{
			return Utils::IsPointInsideEdge( vertices[0], vertices[1], P, weightInfo.w2 )
				 + Utils::IsPointInsideEdge( vertices[1], vertices[2], P, weightInfo.w0 )
				 + Utils::IsPointInsideEdge( vertices[2], vertices[0], P, weightInfo.w1 );
		}

		static Vector3 GetClosestCorner( const dae::Vector4& p0, const dae::Vector4& p1 )
		{
			// Define the 4 corners of the frustum in NDC space
			static const Vector3 corners[] = {
				Vector3( -1.f, -1.f, 0.f ), // Bottom-left
				Vector3( 1.f, -1.f, 0.f ),  // Bottom-right
				Vector3( -1.f, 1.f, 0.f ),  // Top-left
				Vector3( 1.f, 1.f, 0.f )    // Top-right
			};

			float minDistance = FLT_MAX;
			Vector3 closestCorner = corners[0];

			for ( const auto& corner : corners )
			{
				float distance = ( corner - p0 ).SqrMagnitude( );
				distance = std::min( distance, ( corner - p1 ).SqrMagnitude( ) );

				if ( distance < minDistance )
				{
					minDistance = distance;
					closestCorner = corner;
				}
			}

			return closestCorner;
		}
#pragma endregion

		//Just parses vertices and indices
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ( const std::string& filename, std::vector<Vertex_In>& vertices, std::vector<uint32_t>& indices, bool flipAxisAndWinding = true )
		{
			std::ifstream file( filename );
			if ( !file )
				return false;

			std::vector<Vector3> positions{};
			std::vector<Vector3> normals{};
			std::vector<Vector2> UVs{};

			vertices.clear( );
			indices.clear( );

			std::string sCommand;
			// start a while iteration ending when the end of file is reached (ios::eof)
			while ( !file.eof( ) )
			{
				//read the first word of the string, use the >> operator (istream::operator>>) 
				file >> sCommand;
				//use conditional statements to process the different commands	
				if ( sCommand == "#" )
				{
					// Ignore Comment
				}
				else if ( sCommand == "v" )
				{
					//Vertex
					float x, y, z;
					file >> x >> y >> z;

					positions.emplace_back( x, y, z );
				}
				else if ( sCommand == "vt" )
				{
					// Vertex TexCoord
					float u, v;
					file >> u >> v;
					UVs.emplace_back( u, 1 - v );
				}
				else if ( sCommand == "vn" )
				{
					// Vertex Normal
					float x, y, z;
					file >> x >> y >> z;

					normals.emplace_back( x, y, z );
				}
				else if ( sCommand == "f" )
				{
					//if a face is read:
					//construct the 3 vertices, add them to the vertex array
					//add three indices to the index array
					//add the material index as attibute to the attribute array
					//
					// Faces or triangles
					Vertex_In vertex{};
					size_t iPosition, iTexCoord, iNormal;

					uint32_t tempIndices[3];
					for ( size_t iFace = 0; iFace < 3; iFace++ )
					{
						// OBJ format uses 1-based arrays
						file >> iPosition;
						vertex.position = positions[iPosition - 1];

						if ( '/' == file.peek( ) )//is next in buffer ==  '/' ?
						{
							file.ignore( );//read and ignore one element ('/')

							if ( '/' != file.peek( ) )
							{
								// Optional texture coordinate
								file >> iTexCoord;
								vertex.uv = UVs[iTexCoord - 1];
							}

							if ( '/' == file.peek( ) )
							{
								file.ignore( );

								// Optional vertex normal
								file >> iNormal;
								vertex.normal = normals[iNormal - 1];
							}
						}

						vertices.push_back( vertex );
						tempIndices[iFace] = uint32_t( vertices.size( ) ) - 1;
						//indices.push_back(uint32_t(vertices.size()) - 1);
					}

					indices.push_back( tempIndices[0] );
					if ( flipAxisAndWinding )
					{
						indices.push_back( tempIndices[2] );
						indices.push_back( tempIndices[1] );
					}
					else
					{
						indices.push_back( tempIndices[1] );
						indices.push_back( tempIndices[2] );
					}
				}
				//read till end of line and ignore all remaining chars
				file.ignore( 1000, '\n' );
			}

			//Cheap Tangent Calculations
			for ( uint32_t i = 0; i < indices.size( ); i += 3 )
			{
				uint32_t index0 = indices[i];
				uint32_t index1 = indices[size_t( i ) + 1];
				uint32_t index2 = indices[size_t( i ) + 2];

				const Vector3& p0 = vertices[index0].position;
				const Vector3& p1 = vertices[index1].position;
				const Vector3& p2 = vertices[index2].position;
				const Vector2& uv0 = vertices[index0].uv;
				const Vector2& uv1 = vertices[index1].uv;
				const Vector2& uv2 = vertices[index2].uv;

				const Vector3 edge0 = p1 - p0;
				const Vector3 edge1 = p2 - p0;
				const Vector2 diffX = Vector2( uv1.x - uv0.x, uv2.x - uv0.x );
				const Vector2 diffY = Vector2( uv1.y - uv0.y, uv2.y - uv0.y );
				float r = 1.f / Vector2::Cross( diffX, diffY );

				Vector3 tangent = ( edge0 * diffY.y - edge1 * diffY.x ) * r;
				vertices[index0].tangent += tangent;
				vertices[index1].tangent += tangent;
				vertices[index2].tangent += tangent;
			}

			//Create the Tangents (reject)
			for ( auto& v : vertices )
			{
				v.tangent = Vector3::Reject( v.tangent, v.normal ).Normalized( );

				if ( flipAxisAndWinding )
				{
					v.position.z *= -1.f;
					v.normal.z *= -1.f;
					v.tangent.z *= -1.f;
				}

			}

			return true;
		}
#pragma warning(pop)
	}
}