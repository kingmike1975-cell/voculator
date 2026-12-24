// Added for VOCULATOR: gives every RNNoise name that the linker sees its own prefix. JUCE carries a copy of Opus that uses
// some of the same names (pitch_downsample and others), and the linker would quietly mix the two up.
#pragma once
#define _celt_autocorr voc_rn__celt_autocorr
#define _celt_lpc voc_rn__celt_lpc
#define celt_fir voc_rn_celt_fir
#define celt_iir voc_rn_celt_iir
#define celt_pitch_xcorr voc_rn_celt_pitch_xcorr
#define common voc_rn_common
#define compute_band_corr voc_rn_compute_band_corr
#define compute_band_energy voc_rn_compute_band_energy
#define compute_dense voc_rn_compute_dense
#define compute_gru voc_rn_compute_gru
#define compute_rnn voc_rn_compute_rnn
#define denoise_gru voc_rn_denoise_gru
#define denoise_output voc_rn_denoise_output
#define input_dense voc_rn_input_dense
#define interp_band_gain voc_rn_interp_band_gain
#define noise_gru voc_rn_noise_gru
#define opus_fft_alloc voc_rn_opus_fft_alloc
#define opus_fft_alloc_arch_c voc_rn_opus_fft_alloc_arch_c
#define opus_fft_alloc_twiddles voc_rn_opus_fft_alloc_twiddles
#define opus_fft_c voc_rn_opus_fft_c
#define opus_fft_free voc_rn_opus_fft_free
#define opus_fft_free_arch_c voc_rn_opus_fft_free_arch_c
#define opus_fft_impl voc_rn_opus_fft_impl
#define opus_ifft_c voc_rn_opus_ifft_c
#define pitch_downsample voc_rn_pitch_downsample
#define pitch_filter voc_rn_pitch_filter
#define pitch_search voc_rn_pitch_search
#define remove_doubling voc_rn_remove_doubling
#define rnnoise_create voc_rn_rnnoise_create
#define rnnoise_destroy voc_rn_rnnoise_destroy
#define rnnoise_get_size voc_rn_rnnoise_get_size
#define rnnoise_init voc_rn_rnnoise_init
#define rnnoise_process_frame voc_rn_rnnoise_process_frame
#define vad_gru voc_rn_vad_gru
#define vad_output voc_rn_vad_output
