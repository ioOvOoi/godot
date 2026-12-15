/**************************************************************************/
/*  temporal_upscaler.h                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "core/math/projection.h"
#include "core/math/vector2.h"
#include "core/math/vector2i.h"
#include "core/string/ustring.h"
#include "core/templates/rid.h"

class Viewport;

// 有效输入尺寸以像素计，可能小于纹理分配尺寸。速度为 UV 差，抖动为输入像素。
struct TemporalUpscaleParameters {
	Size2i internal_size;
	RID color;
	RID depth;
	RID velocity;
	RID reactive;
	RID exposure;
	RID output;
	float z_near = 0.0f;
	float z_far = 0.0f;
	float fovy = 0.0f;
	Vector2 jitter;
	float delta_time = 0.0f;
	float sharpness = 0.0f;
	bool reset_accumulation = false;
	Projection reprojection;
};

// 静态模块在场景初始化时注册，退出前撤销。除编辑器诊断外均由渲染线程调用。
struct TemporalUpscaler {
	static inline const TemporalUpscaler *provider = nullptr;
	bool (*begin_frame)();
	void (*release_target)(RID, bool);
	// 仅在已接管本帧输出时返回 true。返回 false 由引擎立即执行内置路径。
	bool (*submit)(RID, int, Size2i, const TemporalUpscaleParameters &);
	String (*diagnostics)(Viewport *);
};
