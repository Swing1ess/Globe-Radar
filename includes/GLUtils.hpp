#pragma once

#include <filesystem>
#include <vector>

#include <GL/glew.h>
#include <glm/glm.hpp>

/* 

 http://www.opengl-tutorial.org/
*/


struct VertexPosColor
{
    glm::vec3 position;
    glm::vec3 color;
};

struct VertexPosTex
{
    glm::vec3 position;
    glm::vec2 texcoord;
};

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texcoord;
};

struct ImageRGBA
{
    typedef glm::u8vec4 TexelRGBA;

    static_assert( sizeof( TexelRGBA ) == sizeof( std::uint32_t ) );


    std::vector<TexelRGBA> texelData;
    unsigned int width		   = 0;
    unsigned int height		   = 0;

    bool Allocate( unsigned int _width, unsigned int _height )
    {
        width = _width;
        height = _height;

        texelData.resize( width * height );

        return !texelData.empty();
    }

    bool Assign( const std::uint32_t* _TexelData, unsigned int _width, unsigned int _height )
    {
        width = _width;
        height = _height;

        const TexelRGBA* _data = reinterpret_cast<const TexelRGBA*>( _TexelData );

        texelData.assign( _data, _data + width * height );

        return !texelData.empty();
    }

    TexelRGBA GetTexel( unsigned int x, unsigned int y ) const
    {
        return texelData[y * width + x];
    }

    void SetTexel( unsigned int x, unsigned int y,const TexelRGBA& texel )
    {
        texelData[y * width + x] = texel;
    }

    const TexelRGBA* data() const
    {
        return texelData.data();
    }
};

template<typename VertexT>
struct MeshObject
{
    std::vector<VertexT> vertexArray;
    std::vector<GLuint>  indexArray;
};

struct OGLObject
{
    GLuint  vaoID = 0; // Vertex Array Object
    GLuint  vboID = 0; // Vertex Buffer Object
    GLuint  iboID = 0; // Index Buffer Object
    GLsizei count = 0;
};


struct VertexAttributeDescriptor
{
	GLuint index = -1;
    GLuint strideInBytes = 0;
	GLint  numberOfComponents = 0;
	GLenum glType = GL_NONE;
};


GLuint AttachShader( const GLuint programID, GLenum shaderType, const std::filesystem::path& _fileName );
GLuint AttachShaderCode( const GLuint programID, GLenum shaderType, std::string_view shaderCode );
void LinkProgram( const GLuint programID, bool OwnShaders = true );


template <typename VertexT>
[[nodiscard]] OGLObject CreateGLObjectFromMesh( const MeshObject<VertexT>& mesh, std::initializer_list<VertexAttributeDescriptor> vertexAttrDescList )
{
	OGLObject meshGPU = { 0 };


	glCreateBuffers(1, &meshGPU.vboID);

	glNamedBufferData(meshGPU.vboID,
					   mesh.vertexArray.size() * sizeof(VertexT), 
					   mesh.vertexArray.data(),
					   GL_STATIC_DRAW);

	glCreateBuffers(1, &meshGPU.iboID);
	glNamedBufferData(meshGPU.iboID, mesh.indexArray.size() * sizeof(GLuint), mesh.indexArray.data(), GL_STATIC_DRAW);

	meshGPU.count = static_cast<GLsizei>(mesh.indexArray.size());

	glCreateVertexArrays(1, &meshGPU.vaoID);

	glVertexArrayVertexBuffer( meshGPU.vaoID, 0, meshGPU.vboID, 0, sizeof( VertexT ) );

	// attribútumok beállítása 
	for ( const auto& vertexAttrDesc: vertexAttrDescList )
	{
		glEnableVertexArrayAttrib( meshGPU.vaoID, vertexAttrDesc.index );
		glVertexArrayAttribBinding( meshGPU.vaoID, vertexAttrDesc.index, 0 );

        switch ( vertexAttrDesc.glType )
        {
            
        case GL_FLOAT:
		    glVertexArrayAttribFormat(
		    	meshGPU.vaoID,						  // a VAO-hoz tartozó attribútumokat állítjuk be 
		    	vertexAttrDesc.index,				  // a VB-ben található adatok közül a soron következő "indexű" attribútumait állítjuk be 
		    	vertexAttrDesc.numberOfComponents,	  // komponens szám 
		    	vertexAttrDesc.glType,				  // adatok típusa 
		    	GL_FALSE,							  // normalizalt legyen-e 
		    	vertexAttrDesc.strideInBytes       // az attribútum hol kezdődik a sizeof(VertexT)-nyi területen belül 
            );
            break;
        case GL_UNSIGNED_INT: // Az attribútum uint-eket tartalmaz 
            glVertexArrayAttribIFormat(
                meshGPU.vaoID,						  // a VAO-hoz tartozó attribútumokat állítjuk be 
                vertexAttrDesc.index,				  // a VB-ben található adatok közül a soron következő "indexű" attribútumait állítjuk be 
                vertexAttrDesc.numberOfComponents,	  // komponens szám 
                vertexAttrDesc.glType,				  // adatok típusa 
                vertexAttrDesc.strideInBytes       // az attribútum hol kezdődik a sizeof(VertexT)-nyi területen belül 
            );
            break;
        case GL_DOUBLE: // Az attribútum double-öket tartalmaz 
            glVertexArrayAttribLFormat(
                meshGPU.vaoID,						  // a VAO-hoz tartozó attribútumokat állítjuk be 
                vertexAttrDesc.index,				  // a VB-ben található adatok közül a soron következő "indexű" attribútumait állítjuk be 
                vertexAttrDesc.numberOfComponents,	  // komponens szám 
                vertexAttrDesc.glType,				  // adatok típusa 
                vertexAttrDesc.strideInBytes       // az attribútum hol kezdődik a sizeof(VertexT)-nyi területen belül 
            );
            break;
        default: // Minden egyébnél feltételezzük, hogy az attribútum a [0,1] vagy [-1,1] intervallum egészekkel való tömörítése 
                 // Ezért itt bekapcsoljuk a normalizálást. 
            glVertexArrayAttribFormat(
                meshGPU.vaoID,						  // a VAO-hoz tartozó attribútumokat állítjuk be 
                vertexAttrDesc.index,				  // a VB-ben található adatok közül a soron következő "indexű" attribútumait állítjuk be 
                vertexAttrDesc.numberOfComponents,	  // komponens szám 
                vertexAttrDesc.glType,				  // adatok típusa 
                GL_TRUE,							  // normalizalt legyen-e 
                vertexAttrDesc.strideInBytes       // az attribútum hol kezdődik a sizeof(VertexT)-nyi területen belül 
            );
            break;
        }

	}
	glVertexArrayElementBuffer( meshGPU.vaoID, meshGPU.iboID );

	return meshGPU;
}

void CleanOGLObject( OGLObject& ObjectGPU );

[[nodiscard]] ImageRGBA ImageFromFile( const std::filesystem::path& fileName, bool needsFlip = true );
GLsizei NumberOfMIPLevels( const ImageRGBA& );

inline GLint ul( GLuint programID, const GLchar* uniformName ) noexcept
{
    // https://registry.khronos.org/OpenGL-Refpages/gl4/html/glGetUniformLocation.xhtml
    return glGetUniformLocation( programID, uniformName );
}

inline GLint ul(const GLchar* uniformName) noexcept
{
    GLint prog; glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    if (prog == 0) {
        glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 1, GL_DEBUG_SEVERITY_HIGH, -1, "Trying to get uniform location but no shader is active.");
        return -1;
    }
    return ul(prog, uniformName);
}



struct Ray
{
    glm::vec3 origin; 
    glm::vec3 direction;
};


struct Intersection
{
    glm::vec2 uv;
    glm::vec3 position;
    float t;
};

bool HitPlane( const Ray& ray, const glm::vec3& planeQ, const glm::vec3& planeI, const glm::vec3& planeJ, Intersection& result );

bool HitSphere( const Ray& ray, const glm::vec3& sphereCenter, float sphereRadius, Intersection& result );
