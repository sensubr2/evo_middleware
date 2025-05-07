#pragma once

/** \mainpage
 * # How to build
 *
 * Currently the tool was tested on Linux and macOS, and should also compile
 * well on other platforms with small modifications.
 *
 * ## Opus
 *
 * 1. Optain the Opus 1.1.2 source code, and extract it to `opus-1.1.2` next to
 *    `OpusVADLib`.
 * 2. `cd opus-1.1.2 && patch -p1 < ../opus.patch`.
 * 3. Run `./configure`. You may need to add options based on the needs of your
 *    target architecture.
 * 4. `make`.
 *
 * ## OpusVADLib
 *
 * Simply run `make`. It should pick up the `libopus` library from
 * `../opus-1.1.2/.libs`. If you compiled or installed the library elsewhere,
 * adjust the `Makefile`.
 *
 * ## OpusVADTool
 *
 * Again, run `make`. To run the compiled program, you will need to set the
 * `LD_LIBRARY_PATH` environment variable (or `DYLD_LIBRARY_PATH` on macOS).
 *
 * ## Static Compilation
 *
 * If you prefer having a static executable or library, you might want to
 * link directly with `opus-1.1.2/.libs/libopus.a` and `OpusVADLib/opusvad.o`.
 *
 * To create a static executable on Linux with no dependency, you can use
 * [musl libc](http://www.musl-libc.org/). For such an example, look at the
 * `Makefile` of OpusVADTool: Set the `USEMUSL` environment variable to a
 * non-emtpy value, and run `make`.
 *
 * ## OpusVADJava
 *
 * This is a small example of using the library from Java using JNI.
 *
 * 1. In `OpusVADLib`, run `make clean libopusvadjava.so` (on macOS,
 *    `make clean libopusvadjava.dylib`).
 * 2. In `OpusVADJava`, run `mvn install`.
 * 3. Adjust `LD_LIBRARY_PATH` (or `DYLD_LIBRARY_PATH` on macOS), and
 *    run `java -jar target/OpusVADJava-0.0.1.jar in.pcm`.
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef OPUSVAD_INTERNAL
typedef int OpusVAD;
#endif

/** @defgroup OPUSVAD_error_codes Error codes
 * @{
 */
#define OPUSVAD_OK 0 /*!< No error */
#define OPUSVAD_ALLOC_FAILED -1 /*!< Memory allocation error */
#define OPUSVAD_OPUS_ERROR -2 /*!< Error with the Opus codec */
#define OPUSVAD_TOO_LARGE -3 /*!< Input memory given is too large */
#define OPUSVAD_TOO_SMALL -4 /*!< Ouput memory given is too small */
/**@}*/

/** @defgroup OPUSVAD_vad_flags VAD result flags
 * @{
 * The function #opusvad_get_vad_result will return up to three events,
 * in seqence, during the processing of an audio stream:
 * 1. #OPUSVAD_VAD_BOS , to mark the position of where speech
 *    recognition should be performed.
 * 2. #OPUSVAD_VAD_CONFIRMED , to confirm that speech was detected
 *    in the current stream. It is possible to have #OPUSVAD_VAD_BOS
 *    not followed by #OPUSVAD_VAD_CONFIRMED if, after further analysis,
 *    the stream only contained noise.
 * 3. #OPUSVAD_VAD_EOS , if there is sufficient silence following
 *    #OPUSVAD_VAD_CONFIRMED.
 *
 * It is our recommendation to buffer up to #opusvad_get_max_buffer_samples
 * samples until #OPUSVAD_VAD_BOS, then from that position buffer all
 * the samples until #OPUSVAD_VAD_CONFIRMED, in which case you can flush
 * the audio buffer (from #OPUSVAD_VAD_BOS) to the speech recognizer and
 * stream the rest of the samples in real time, or simply don't perform
 * any recognition if no #OPUSVAD_VAD_CONFIRMED is received.
 */
#define OPUSVAD_VAD_NONE 0 /*!< No event */

/** Beginning Of Speech.
  *
  * It is recommended to begin speech recognition at the position
  * for this event.
  *
  * It may be positioned slightly before the actual
  * beginning of speech as to reduce clipping and include some
  * background silence acoustics to maximize accuracy.
  *
  * The position will be at most #opusvad_get_max_buffer_samples
  * less than the latest encoded audio sample.
  */
#define OPUSVAD_VAD_BOS  1

#define OPUSVAD_VAD_EOS  2 /*!< End Of Speech. */

/** Voice Activity Detection Confirmed.
  *
  * Voice activity is confirmed for the current audio steam.
  */
#define OPUSVAD_VAD_CONFIRMED 3
/**@}*/

/** @defgroup OPUSVAD_functions OpusVAD functions
 * @{
 */

/** Creates the VAD Tool.
  * You should use #opusvad_destroy to dispose of the OpusVAD state memory.
  *
  * @warning You should not reuse the same OpusVAD state across multiple
  * separate audio streams, concurrently or sequentially.
  * @param [out] error `int*`: The error code.
  * @returns The OpusVAD, or a null pointer if there was an error
  *          (inspect the error value).
  * @retval #OPUSVAD_OK : There was no error.
  * @retval #OPUSVAD_ALLOC_FAILED : Cannot allocate memory.
  * @retval #OPUSVAD_OPUS_ERROR : Error with OPUS.
  */
extern OpusVAD* opusvad_create(int *error);

/** Get the number of samples expected in each frame.
  * The value should remain consistently the same for a given OpusVAD
  * instance.
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @returns The number of samples per frame.
  */
extern int opusvad_get_frame_size(OpusVAD *vad);

/** Get the maximum distance back an event can refer.
  * Use this value as a minimum size for your audio buffer.
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @returns The distance, in samples.
  */
extern int opusvad_get_max_buffer_samples(OpusVAD *vad);

/** Process some audio.
  * This normally expects exactly the number of samples returned by
  * #opusvad_get_frame_size.
  * If there are less, it is assumed the given samples
  * are followed by silence for the remainder of the frame. This is
  * normally done at the end of the input audio stream if the length of
  * the input audio isn't a multiple of the frame size.
  *
  * Each sample should a 16 bits, signed, little-endian, PCM mono
  * audio signal. The signal is clocked at 16000 samples per second.
  *
  * Following this function call, you can make use of the following to
  * get information about the audio up to this point:
  *
  * * #opusvad_get_vad_result
  * * #opusvad_get_opusencoded
  *
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @param [in] frame `short*`: The input audio samples.
  * @param [in] num_samples `unsigned int`: The number of samples in `frame`.
  * @returns An error code, if any.
  * @retval #OPUSVAD_OK : There was no error.
  * @retval #OPUSVAD_TOO_LARGE: More samples than the frame size returned
  *                             by #opusvad_get_frame_size was given.
  */
extern int opusvad_process_audio(OpusVAD *vad, short *frame, unsigned int num_samples);

/** Process some audio encoded in IMA ADPCM.
  * This has the same behaviour as #opusvad_process_audio, but takes
  * as input IMA ADPCM samples.
  *
  * If high_nibble_first is set to 1, the bytes must be encoded with top
  * nibble first, then bottom nibble (n0n1 n2n3 ...). Otherwise, the bytes
  * must be encoded with low nibble first (n1n0 n3n2 ...).
  *
  * Each sample should be 4 bits ADPCM, mono. The signal is clocked at 16000
  * samples per second.
  *
  * This normally expects exactly the number of samples returned by
  * #opusvad_get_frame_size.
  * If there are less, it is assumed the given samples
  * are followed by silence for the remainder of the frame. This is
  * normally done at the end of the input audio stream if the length of
  * the input audio isn't a multiple of the frame size.
  * It is assumed that the number of samples is a multiple of 2 (so that
  * the memory size fits in whole bytes), and as such #opusvad_get_frame_size
  * is always guaranteed to be a multiple of 2.
  *
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @param [in] frame `unsigned char*`: The input ADPCM samples.
  * @param [in] num_samples `unsigned int`: The number of samples in `frame`.
  * @returns An error code, if any.
  * @retval #OPUSVAD_OK : There was no error.
  * @retval #OPUSVAD_TOO_LARGE: More samples than the frame size returned
  *                             by #opusvad_get_frame_size was given.
  */
extern int opusvad_process_audio_adpcm(OpusVAD *vad, unsigned char *frame, unsigned int num_samples, int high_nibble_first);

/** Get the encoded OPUS frame.
  * The encoded OPUS frame should be at most #opusvad_get_frame_size * 2 bytes,
  * though usually much less.
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @param [out] data `unsigned char*`: The OPUS encoded frame.
  * @param [in] max_bytes `unsigned int`: The maximum number of bytes that
  *                                       can be copied to `data`.
  * @returns The number of bytes in the OPUS encoded frame, or an error code.
  * @retval #OPUSVAD_TOO_SMALL: Not enough bytes for the OPUS encoded frame.
  */
extern int opusvad_get_opusencoded(OpusVAD *vad, unsigned char *data, unsigned int max_bytes);

/** Returns current VAD result, if any.
  * It may be possible that there could be more than one VAD result available
  * after a single frame. You can call this function multiple times until the
  * result is #OPUSVAD_VAD_NONE to retrieve all the available events. The
  * latest event of each type is stored indefinitely until retrieved.
  *
  * The value of `sample_pos` can be at most #opusvad_get_max_buffer_samples
  * before the current number of samples that were processed by OpusVAD since
  * it was created.
  *
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @param [out] result `int*`: The VAD result. See @ref OPUSVAD_vad_flags .
  * @param [out] sample_pos `unsigned int*`: The sample position of the VAD result.
  * @returns An error code, if any.
  * @retval #OPUSVAD_OK : There was no error.
  */
extern int opusvad_get_vad_result(OpusVAD *vad, int *result, unsigned int *sample_pos);

/** Destroy the VAD Tool state
  * @param [in] vad `OpusVAD*`: The VAD tool state to destroy.
  * @returns An error code, if any.
  * @retval #OPUSVAD_OK : There was no error.
  */
extern int opusvad_destroy(OpusVAD *vad);

/** Set the OPUS encoder computational complexity.
  *
  * A higher complexity value will take more time to process the audio, but
  * the VAD can be potentially more accurate.
  *
  * @param [in] vad `OpusVAD*`: The VAD tool state.
  * @param [in] int The complexity. Smallest is 0, highest is 10
  * @returns An error code, if any.
  * @retval #OPUSVAD_OK : There was no error.
  * @retval #OPUSVAD_TOO_SMALL: The complexity value was smaller than 0.
  * @retval #OPUSVAD_TOO_LARGE: The complexity value was higher than 10.
  */
extern int opusvad_set_complexity(OpusVAD *vad, int complexity);

/**@}*/

#ifdef __cplusplus
}
#endif
