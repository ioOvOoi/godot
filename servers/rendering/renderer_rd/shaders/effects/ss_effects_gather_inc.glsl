// SSAO 和 SSIL 共用四层去交错深度。奇数边长的末像素保留到下一级。
ivec2 deinterleaved_size() {
	int step_size = 2 * params.size_multiplier;
	return (params.screen_size + step_size - 1) / step_size;
}

float sample_active_depth(vec2 uv, float mip) {
	int level = int(clamp(mip + 0.5, 0.0, 3.0));
	ivec2 size = (deinterleaved_size() + (1 << level) - 1) >> level;
	// 保持最近邻镜像寻址，镜像轴在有效区边缘。
	vec2 mirrored = 1.0 - abs(fract(uv * 0.5) * 2.0 - 1.0);
	return texelFetch(source_depth_mipmaps, ivec3(min(ivec2(mirrored * size), size - 1), params.pass), level).x;
}
