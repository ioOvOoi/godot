// 在逻辑像素空间限制滤波范围，再换算为附件的归一化坐标。
vec2 active_region_uv(vec2 uv, vec2 active_size, ivec2 capacity) {
	return clamp(uv * active_size, vec2(0.5), active_size - 0.5) / vec2(capacity);
}
