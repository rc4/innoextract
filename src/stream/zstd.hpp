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

/*!
 * \file
 *
 * Zstandard decompression filter to be used with boost::iostreams.
 */
#ifndef INNOEXTRACT_STREAM_ZSTD_HPP
#define INNOEXTRACT_STREAM_ZSTD_HPP

#include "configure.hpp"

#if INNOEXTRACT_HAVE_ZSTD

#include <stddef.h>
#include <iosfwd>
#include <string>

#include <boost/iostreams/filter/symmetric.hpp>
#include <boost/noncopyable.hpp>

namespace stream {

//! Error thrown if there was an error in a Zstandard stream
struct zstd_error : public std::ios_base::failure {
	
	zstd_error(const std::string & msg, size_t code)
		: std::ios_base::failure(msg), error_code(code) { }
	
	//! \return the libzstd code for the error.
	size_t error() const { return error_code; }
	
private:
	
	size_t error_code;
};

class inno_zstd_decompressor_impl : private boost::noncopyable {
	
public:
	
	typedef char char_type;
	
	inno_zstd_decompressor_impl() : stream(NULL), reached_end_of_frame(false) { }
	~inno_zstd_decompressor_impl() { close(); }
	
	bool filter(const char * & begin_in, const char * end_in,
	            char * & begin_out, char * end_out, bool flush);
	
	void close();
	
private:
	
	void * stream;
	bool reached_end_of_frame;
	
};

template <class Allocator = std::allocator<char> >
class zstd_decompressor
	: public boost::iostreams::symmetric_filter<inno_zstd_decompressor_impl, Allocator> {
	
public:
	
	explicit zstd_decompressor(int buffer_size = boost::iostreams::default_device_buffer_size)
		: boost::iostreams::symmetric_filter<inno_zstd_decompressor_impl, Allocator>(buffer_size) { }
	
};

/*!
 * A filter that decompresses Zstandard streams found in Inno Setup 7.2.0+ installers,
 * to be used with boost::iostreams.
 */
typedef zstd_decompressor<> inno_zstd_decompressor;

} // namespace stream

#endif // INNOEXTRACT_HAVE_ZSTD

#endif // INNOEXTRACT_STREAM_ZSTD_HPP
