// Copyright (C) 2026 Vincent Hamp
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

/// Platform dependent socket header
///
/// \file   z21/socket.h
/// \author Vincent Hamp
/// \date   19/04/2024

#pragma once

// https://stackoverflow.com/questions/67726142/how-can-i-use-sys-socket-h-on-windows
// https://stackoverflow.com/questions/3531474/socklen-t-undeclared-when-compiling-c-code
#if defined __has_include
#  if __has_include(<arpa/inet.h>)
#    include <arpa/inet.h>
#  endif
#  if __has_include(<sys/socket.h>)
#    include <sys/socket.h>
#  endif
#  if __has_include(<ws2tcpip.h>)
#    include <ws2tcpip.h>
#  endif
#else
#  error "__has_include not supported"
#endif
