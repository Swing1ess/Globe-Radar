#pragma once

#include <string>
#include "MyApp.h"
#include <exception>
#include <future>
#include <memory>

struct TextureData 
{
	std::string filename;
	GLuint* textureID;
};

enum class TextureType { Ktx2, StandardImage };
enum class TextureLoadType { Ktx2_Linear, Ktx2_Parallel, StandardImage_Linear, StandardImage_Parallel };

struct PreparedTexture {
	TextureType type = TextureType::StandardImage;
	std::string filename;
	bool ok = false;

	//KTX2
	ktxTexture2* ktx = nullptr;

	//StandardImage
	ImageRGBA image;
};

PreparedTexture PrepareStandardImageOnWorker(const std::string& filename) {
	auto startTime = std::chrono::steady_clock::now();
	PreparedTexture out{ TextureType::StandardImage, filename, false };

	ImageRGBA image = ImageFromFile(filename, false);

	out.image = image;
	out.ok = true;
	auto preparationTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - startTime);
	std::cout << "Prepared Image texture: " << filename << " - "
		<< preparationTime.count() << " ms" << std::endl;
	return out;
}

PreparedTexture PrepareKtxOnWorker(const std::string& filename, ktx_transcode_fmt_e targetFormat) {
	auto startTime = std::chrono::steady_clock::now();
	PreparedTexture out{ TextureType::Ktx2, filename, false };

	ktxTexture2* tex = nullptr;
	if (ktxTexture2_CreateFromNamedFile(filename.c_str(),
		KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &tex) != KTX_SUCCESS) {
		return out;
	}

	if (ktxTexture2_NeedsTranscoding(tex)) {
		if (ktxTexture2_TranscodeBasis(tex, targetFormat, 0) != KTX_SUCCESS) {
			ktxTexture2_Destroy(tex);
			return out;
		}
	}

	out.ktx = tex;
	out.ok = true;
	auto preparationTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - startTime);
	std::cout << "Prepared KTX2 texture: " << filename << " - "
		<< preparationTime.count() << " ms" << std::endl;
	return out;
}

inline ktx_transcode_fmt_e GetKtxTargetFormat() {
	return (GLEW_VERSION_4_2 || GLEW_ARB_texture_compression_bptc)
		? KTX_TTF_BC7_RGBA
		: KTX_TTF_RGBA32;
}


bool isKTXTexture = false;

struct PreparedKtx {
	std::string filename;
	ktxTexture2* texture = nullptr;
	KTX_error_code result = KTX_SUCCESS;
	std::chrono::milliseconds preparationTime{ 0 };
};

bool LoadKTX2Texture(TextureData data) {
	auto startTime = std::chrono::steady_clock::now();

	ktxTexture2* kTexture;
	KTX_error_code result;
	GLenum target, glerror;

	result = ktxTexture2_CreateFromNamedFile(data.filename.c_str(), KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &kTexture);
	if (result != KTX_SUCCESS) {
		return false;
	}
	if (ktxTexture2_NeedsTranscoding(kTexture)) {
		result = ktxTexture2_TranscodeBasis(kTexture, GetKtxTargetFormat(), 0);
		if (result != KTX_SUCCESS) {
			return false;
		}
	}
	result = ktxTexture_GLUpload(ktxTexture(kTexture), data.textureID, &target, &glerror);
	ktxTexture2_Destroy(kTexture);
	if (result != KTX_SUCCESS || glerror != GL_NO_ERROR) {
		return false;
	}

	
	auto uploadTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - startTime);
	std::cout << "Uploaded KTX2 texture: " << data.filename << " - "
		<< uploadTime.count() << " ms" << std::endl;
	return true;
}

bool LoadKTX2TextureParallel(std::vector<TextureData>& data) {
	const KTX_error_code initResult =
		ktxLoadOpenGL((PFNGLGETPROCADDRESS)SDL_GL_GetProcAddress);
	if (initResult != KTX_SUCCESS) {
		std::cerr << "Failed to initialize libktx for OpenGL: "
			<< ktxErrorString(initResult) << std::endl;
		return false;
	}

	const auto start = std::chrono::steady_clock::now();
	std::vector<std::future<PreparedTexture>> futures;
	futures.reserve(data.size());
	for (const TextureData& texture : data) {
		futures.emplace_back(std::async(
			std::launch::async, PrepareKtxOnWorker, texture.filename, GetKtxTargetFormat()));
	}

	std::vector<PreparedTexture> prepared;
	prepared.reserve(data.size());
	bool allPrepared = true;
	for (size_t i = 0; i < futures.size(); ++i) {
		try {
			PreparedTexture result = futures[i].get();
			if (!result.ok || result.ktx == nullptr) {
				std::cerr << "Failed to prepare KTX2 texture: " << data[i].filename << std::endl;
				allPrepared = false;
			}
			prepared.push_back(std::move(result));
		}
		catch (const std::exception& error) {
			std::cerr << "KTX2 preparation failed for " << data[i].filename
				<< ": " << error.what() << std::endl;
			allPrepared = false;
			prepared.emplace_back();
		}
	}
	if (!allPrepared) {
		for (PreparedTexture& texture : prepared) {
			if (texture.ktx != nullptr) {
				ktxTexture2_Destroy(texture.ktx);
				texture.ktx = nullptr;
			}
		}
		return false;
	}

	std::vector<GLuint> textureIDs(data.size(), 0);
	for (size_t i = 0; i < prepared.size(); ++i) {
		GLenum target = GL_NONE;
		GLenum glerror = GL_NO_ERROR;
		const KTX_error_code uploadResult = ktxTexture_GLUpload(
			ktxTexture(prepared[i].ktx), &textureIDs[i], &target, &glerror);
		ktxTexture2_Destroy(prepared[i].ktx);
		prepared[i].ktx = nullptr;

		if (uploadResult != KTX_SUCCESS || glerror != GL_NO_ERROR || textureIDs[i] == 0) {
			std::cerr << "Failed to upload KTX2 texture: " << data[i].filename
				<< " (" << ktxErrorString(uploadResult) << ", GL error 0x"
				<< glerror << ')' << std::endl;
			for (GLuint textureID : textureIDs) {
				if (textureID != 0) {
					glDeleteTextures(1, &textureID);
				}
			}
			return false;
		}
	}

	for (size_t i = 0; i < data.size(); ++i) {
		*data[i].textureID = textureIDs[i];
	}

	const auto uploadTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start);
	std::cout << "Prepared and uploaded KTX2 textures - "
		<< uploadTime.count() << " ms" << std::endl;
	return true;
}

bool LoadImageTexture(const TextureData& data) {
	auto startTime = std::chrono::steady_clock::now();

	if (data.textureID == nullptr) {
		return false;
	}

	ImageRGBA image = ImageFromFile(data.filename, false);
	if (image.width == 0 || image.height == 0 || image.texelData.empty()) {
		return false;
	}

	//auto uploadTime = std::chrono::duration_cast<std::chrono::milliseconds>(
	//	std::chrono::steady_clock::now() - startTime);
	//std::cout << "Loaded Image texture: " << data.filename << " - "
	//	<< uploadTime.count() << " ms" << std::endl;
	//startTime = std::chrono::steady_clock::now();

	GLuint newTextureID = 0;
	glCreateTextures(GL_TEXTURE_2D, 1, &newTextureID);
	if (newTextureID == 0) {
		return false;
	}

	const GLsizei mipLevels = NumberOfMIPLevels(image);
	glTextureStorage2D(newTextureID, mipLevels, GL_RGBA8,
		static_cast<GLsizei>(image.width), static_cast<GLsizei>(image.height));
	glTextureSubImage2D(newTextureID, 0, 0, 0,
		static_cast<GLsizei>(image.width), static_cast<GLsizei>(image.height),
		GL_RGBA, GL_UNSIGNED_BYTE, image.data());
	glGenerateTextureMipmap(newTextureID);

	if (*data.textureID != 0) {
		glDeleteTextures(1, data.textureID);
	}
	*data.textureID = newTextureID;

	auto uploadTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - startTime);
	std::cout << "Uploaded Image texture: " << data.filename << " - "
		<< uploadTime.count() << " ms" << std::endl;
	return true;
}

bool LoadImageTextureParallel(const std::vector<TextureData>& data) {
	for (const TextureData& texture : data) {
		if (texture.textureID == nullptr) {
			std::cerr << "Missing texture ID destination for: " << texture.filename << std::endl;
			return false;
		}
	}

	const auto startTime = std::chrono::steady_clock::now();
	std::vector<std::future<PreparedTexture>> futures;
	futures.reserve(data.size());
	try {
		for (const TextureData& texture : data) {
			futures.emplace_back(std::async(
				std::launch::async, PrepareStandardImageOnWorker, texture.filename));
		}
	}
	catch (const std::exception& error) {
		std::cerr << "Failed to start image texture preparation: " << error.what() << std::endl;
		return false;
	}

	std::vector<PreparedTexture> prepared;
	prepared.reserve(data.size());
	bool allPrepared = true;
	for (size_t i = 0; i < futures.size(); ++i) {
		try {
			PreparedTexture result = futures[i].get();
			if (!result.ok) {
				std::cerr << "Failed to prepare Image texture: " << data[i].filename << std::endl;
				allPrepared = false;
			}
			prepared.push_back(std::move(result));
		}
		catch (const std::exception& error) {
			std::cerr << "Image texture preparation failed for " << data[i].filename
				<< ": " << error.what() << std::endl;
			allPrepared = false;
			prepared.emplace_back();
		}
	}
	if (!allPrepared) {
		return false;
	}

	std::vector<GLuint> textureIDs(data.size(), 0);
	for (size_t i = 0; i < prepared.size(); ++i) {
		glCreateTextures(GL_TEXTURE_2D, 1, &textureIDs[i]);
		if (textureIDs[i] == 0) {
			std::cerr << "Failed to create GL texture for: " << data[i].filename << std::endl;
			for (GLuint textureID : textureIDs) {
				if (textureID != 0) {
					glDeleteTextures(1, &textureID);
				}
			}
			return false;
		}

		const GLsizei mipLevels = NumberOfMIPLevels(prepared[i].image);
		glTextureStorage2D(textureIDs[i], mipLevels, GL_RGBA8,
			static_cast<GLsizei>(prepared[i].image.width), static_cast<GLsizei>(prepared[i].image.height));
		glTextureSubImage2D(textureIDs[i], 0, 0, 0,
			static_cast<GLsizei>(prepared[i].image.width), static_cast<GLsizei>(prepared[i].image.height),
			GL_RGBA, GL_UNSIGNED_BYTE, prepared[i].image.data());
		glGenerateTextureMipmap(textureIDs[i]);
	}

	for (size_t i = 0; i < data.size(); ++i) {
		if (*data[i].textureID != 0) {
			glDeleteTextures(1, data[i].textureID);
		}
		*data[i].textureID = textureIDs[i];
	}

	const auto uploadTime = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - startTime);
	std::cout << "Prepared and uploaded Image textures - "
		<< uploadTime.count() << " ms" << std::endl;
	return true;
}

bool LoadTexture(std::vector<TextureData>& data, TextureLoadType loadType) {
	switch (loadType) {
	case TextureLoadType::Ktx2_Linear:
		isKTXTexture = true;
		for (const TextureData& texture : data) {
			if (!LoadKTX2Texture(texture)) {
				std::cerr << "Failed to load KTX2 texture: " << texture.filename << std::endl;
				return false;
			}
		}
		return true;
		break;
	case TextureLoadType::Ktx2_Parallel:
		isKTXTexture = true;
		if (!LoadKTX2TextureParallel(data)) {
			std::cerr << "Failed to load KTX2 textures in parallel." << std::endl;
			return false;
		}
		return true;
		break;
	case TextureLoadType::StandardImage_Linear:
		for (const TextureData& texture : data) {
			if (!LoadImageTexture(texture)) {
				std::cerr << "Failed to load Image texture: " << texture.filename << std::endl;
				return false;
			}
		}
		return true;
		break;
	case TextureLoadType::StandardImage_Parallel:
		if (!LoadImageTextureParallel(data)) {
			std::cerr << "Failed to load Image textures in parallel." << std::endl;
			return false;
		}
		return true;
		break;
	default:
		std::cerr << "Unknown texture load type." << std::endl;
		return false;
	}
}
