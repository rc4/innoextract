/*
 * Copyright (C) 2026 rc4
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the author(s) be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "stream/zstd.hpp"

#include <zstd.h>

#include "util/test.hpp"

#ifdef INNOEXTRACT_BUILD_TESTS
#include <sstream>
#include <vector>
#include <boost/iostreams/chain.hpp>
#include <boost/iostreams/device/array.hpp>
#include <boost/iostreams/filtering_stream.hpp>
#include <boost/iostreams/read.hpp>
#endif

namespace stream {

bool inno_zstd_decompressor_impl::filter(const char * & begin_in, const char * end_in,
                                         char * & begin_out, char * end_out, bool flush) {
	
	if(reached_end_of_frame) {
		return false;
	}
	
	if(!stream) {
		ZSTD_DStream * dstream = ZSTD_createDStream();
		if(!dstream) {
			throw zstd_error("zstd init error", 0);
		}
		size_t init_ret = ZSTD_initDStream(dstream);
		if(ZSTD_isError(init_ret)) {
			ZSTD_freeDStream(dstream);
			throw zstd_error(std::string("zstd init error: ") + ZSTD_getErrorName(init_ret), init_ret);
		}
		stream = dstream;
	}
	
	ZSTD_DStream * dstream = static_cast<ZSTD_DStream *>(stream);
	
	ZSTD_inBuffer input = { begin_in, size_t(end_in - begin_in), 0 };
	ZSTD_outBuffer output = { begin_out, size_t(end_out - begin_out), 0 };
	
	size_t ret = ZSTD_decompressStream(dstream, &output, &input);
	if(ZSTD_isError(ret)) {
		throw zstd_error(std::string("zstd decompression error: ") + ZSTD_getErrorName(ret), ret);
	}
	
	begin_in += input.pos;
	begin_out += output.pos;
	
	if(ret == 0) {
		reached_end_of_frame = true;
		return false;
	}
	
	if(flush && input.pos == 0 && output.pos == 0) {
		throw zstd_error("truncated zstd stream", 0);
	}
	
	return true;
}

void inno_zstd_decompressor_impl::close() {
	
	if(stream) {
		ZSTD_DStream * dstream = static_cast<ZSTD_DStream *>(stream);
		ZSTD_freeDStream(dstream);
		stream = NULL;
	}
	reached_end_of_frame = false;
}

INNOEXTRACT_TEST(zstd,
	// Round-trip small payload
	{
		size_t bound = ZSTD_compressBound(testlen);
		std::vector<char> compressed(bound);
		size_t csize = ZSTD_compress(&compressed[0], bound, testdata, testlen, 3);
		test("compress small", !ZSTD_isError(csize));
		
		boost::iostreams::filtering_istream fis;
		fis.push(inno_zstd_decompressor(), 16);
		fis.push(boost::iostreams::array_source(&compressed[0], csize));
		
		std::ostringstream out;
		out << fis.rdbuf();
		std::string result = out.str();
		test("decompress small size", result.size() == testlen);
		if(result.size() == testlen) {
			test_equals("decompress small data", result.data(), testdata, testlen);
		}
	}
	// Round-trip multi-chunk payload (>64 KiB)
	{
		std::string large;
		large.reserve(100000);
		while(large.size() < 100000) {
			large.append(testdata, testlen);
		}
		size_t bound = ZSTD_compressBound(large.size());
		std::vector<char> compressed(bound);
		size_t csize = ZSTD_compress(&compressed[0], bound, large.data(), large.size(), 1);
		test("compress large", !ZSTD_isError(csize));
		
		boost::iostreams::filtering_istream fis;
		fis.push(inno_zstd_decompressor(), 64);
		fis.push(boost::iostreams::array_source(&compressed[0], csize));
		
		std::ostringstream out;
		out << fis.rdbuf();
		std::string result = out.str();
		test("decompress large size", result.size() == large.size());
		if(result.size() == large.size()) {
			test_equals("decompress large data", result.data(), large.data(), large.size());
		}
	}
	// Truncated frame raises zstd_error
	{
		size_t bound = ZSTD_compressBound(testlen);
		std::vector<char> compressed(bound);
		size_t csize = ZSTD_compress(&compressed[0], bound, testdata, testlen, 3);
		bool caught = false;
		try {
			boost::iostreams::chain<boost::iostreams::input> chain;
			chain.push(inno_zstd_decompressor(), 16);
			chain.push(boost::iostreams::array_source(&compressed[0], csize / 2));
			char buf[64];
			while(boost::iostreams::read(chain, buf, sizeof(buf)) != EOF) { }
		} catch(const zstd_error &) {
			caught = true;
		}
		test("truncated stream error", caught);
	}
	// Invalid magic raises zstd_error
	{
		const char garbage[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
		bool caught = false;
		try {
			boost::iostreams::chain<boost::iostreams::input> chain;
			chain.push(inno_zstd_decompressor(), 16);
			chain.push(boost::iostreams::array_source(garbage, sizeof(garbage)));
			char buf[64];
			while(boost::iostreams::read(chain, buf, sizeof(buf)) != EOF) { }
		} catch(const zstd_error &) {
			caught = true;
		}
		test("corrupted stream error", caught);
	}
)

} // namespace stream
