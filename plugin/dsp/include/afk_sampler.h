#pragma once

#ifndef ESP_PLATFORM
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
    #include <sndfile.h>
    #include "afk_types.h"
    #include <math.h>

    #define MAX_SAMPLES 2048
    #define MAX_TRANSIENTS 16
    #define PATH "Ressources/samples/"
    #define FILE_NAME "(@truehexpharm)clap 1.wav"

    namespace Steinberg {
    namespace Vst {
    namespace Afk {
    template <class SamplePrecision>
    class Sampler {
    public:  
        Sampler() {}
        ~Sampler() {
        }
        // Initialize sampler with sample rate and frequency
        void initialize(FloatType sampleRate, FloatType frequency) {
            setSampleRate(sampleRate);
            setFrequency(frequency);
        }
        // Set/get sample rate
        void setSampleRate(FloatType newSampleRate) {
            sampleRate = newSampleRate;
        }
        FloatType getSampleRate() const {
            return sampleRate;
        }
        // Set/get frequency
        void setFrequency(FloatType newFrequency) {
            frequency = newFrequency;
        }
        FloatType getFrequency() const {
            return frequency;
        }
        // Create a transient table from a WAV file
        bool loadSample(const char* filename, int num_samples) {
            if (num_samples > MAX_TRANSIENTS) {
                num_samples = MAX_TRANSIENTS;
            }
            const char* output_filename = "afk_transientTables.c";
            TransientSample samples[MAX_TRANSIENTS];
            int loaded_samples = 0;
            // Load all WAV files
            for (int i = 0; i < num_samples; i++) {
                if (load_wav_sample(filename, &samples[loaded_samples])) {
                    loaded_samples++;
                }
            }
            if (loaded_samples == 0) {
                return false;
            }
            // Generate output file
            FILE* output = fopen(output_filename, "w");
            if (!output) {
                return false;
            }
            // Write header
            fprintf(output, "/*\n");
            fprintf(output, " * Generated transient table file\n");
            fprintf(output, " * Created from %d WAV samples\n", loaded_samples);
            fprintf(output, " * Maximum sample length: %d bytes\n", MAX_SAMPLES);
            fprintf(output, " */\n\n");
            //fprintf(output, "#include \"transientTables.h\"\n");
            //fprintf(output, "#include \"config.h\"\n\n");
            // Write defines
            fprintf(output, "#define NUM_TRANSIENTS %d\n", loaded_samples);
            fprintf(output, "#define TRANSIENT_SAMPLE_LENGTH %d\n\n", MAX_SAMPLES);
            // Generate volume table (69 entries like the original)
            generate_volume_table(output, 69);
            // Write sample data array
            fprintf(output, "/* signed 8 bit pcm\n");
            fprintf(output, " *\n");
            fprintf(output, " */\n");
            fprintf(output, "INCCM const int8_t transientData[NUM_TRANSIENTS][TRANSIENT_SAMPLE_LENGTH] =\n{\n");
            for (int i = 0; i < loaded_samples; i++) {
                write_sample_data(output, &samples[i]);
                if (i < loaded_samples - 1) fprintf(output, ",");
                fprintf(output, "\n");
            }
            fprintf(output, "};\n");
            // Write sample name array for reference
            fprintf(output, "\n// Sample names for reference\n");
            fprintf(output, "const char* transientNames[NUM_TRANSIENTS] = {\n");
            for (int i = 0; i < loaded_samples; i++) {
                fprintf(output, "\t\"%s\"", samples[i].name);
                if (i < loaded_samples - 1) fprintf(output, ",");
                fprintf(output, "\n");
            }
            fprintf(output, "};\n");
            fclose(output);
            printf("Generated %s with %d transient samples\n", output_filename, loaded_samples);
            printf("Each sample padded/truncated to %d bytes\n", MAX_SAMPLES);
            return true;
        }
        typedef struct {
            char name[64];
            int8_t data[MAX_SAMPLES];
            int length;
        } TransientSample;
    private:
        FloatType sampleRate = 48000.0f;
        FloatType frequency = 440.0f; 
        int tableIndexIncrement = 0;
        int tableIndex = 0;
        // Function to convert float sample to 8-bit signed PCM
        int8_t float_to_int8(float sample) {
            // Clamp to [-1.0, 1.0] range
            if (sample > 1.0f) sample = 1.0f;
            if (sample < -1.0f) sample = -1.0f;
            // Convert to 8-bit signed range [-128, 127]
            // Note: we use [-127, 127] to avoid asymmetry issues
            int value = (int)(sample * 127.0f);
            if (value > 127) value = 127;
            if (value < -127) value = -127;
            return (int8_t)value;
        }
        // Function to generate a valid C identifier from filename
        void generate_identifier(const char* filename, char* identifier) {
            const char* basename = strrchr(filename, '/');
            if (basename) basename++;
            else basename = filename;
            const char* dot = strrchr(basename, '.');
            int len = dot ? (dot - basename) : strlen(basename);
            int j = 0;
            for (int i = 0; i < len && j < 63; i++) {
                char c = basename[i];
                if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
                    (c >= '0' && c <= '9' && j > 0) || c == '_') {
                    identifier[j++] = c;
                } else if (c == ' ' || c == '-') {
                    identifier[j++] = '_';
                }
            }
            identifier[j] = '\0';
            // Ensure it starts with a letter or underscore
            if (identifier[0] >= '0' && identifier[0] <= '9') {
                memmove(identifier + 1, identifier, strlen(identifier) + 1);
                identifier[0] = '_';
            }
        }
        // Function to load WAV file and convert to 8-bit signed PCM
        int load_wav_sample(const char* filename, TransientSample* sample) {
            SF_INFO sfinfo;
            SNDFILE* file;
            memset(&sfinfo, 0, sizeof(sfinfo));
            file = sf_open(filename, SFM_READ, &sfinfo);
            if (!file) {
                return 0;
            }
            // Calculate how many samples to read (limit to MAX_SAMPLES)
            int samples_to_read = (int)sfinfo.frames;
            if (samples_to_read > MAX_SAMPLES) {
                samples_to_read = MAX_SAMPLES;
            }
            // Read samples as float
            float* buffer = (float*)malloc(samples_to_read * (int)sfinfo.channels * sizeof(float));
            if (!buffer) {
                sf_close(file);
                return 0;
            }
            sf_count_t read_count = sf_readf_float(file, buffer, samples_to_read);
            sf_close(file);
            // Convert to mono if stereo (take left channel)
            for (int i = 0; i < read_count; i++) {
                float sample_value = buffer[i * sfinfo.channels];
                sample->data[i] = float_to_int8(sample_value);
            }
            sample->length = (int)read_count;
            generate_identifier(filename, sample->name);
            free(buffer);
            return 1;
        }
        // Function to generate volume table
        void generate_volume_table(FILE* output, int table_size) {
            for (int i = 0; i < table_size; i++) {
                float volume = 1.0f - ((float)i / (float)(table_size - 1));
                fprintf(output, "%.6f", volume);
                if (i < table_size - 1) fprintf(output, ", ");
                if ((i + 1) % 5 == 0) fprintf(output, "\n");
            }
            fprintf(output, "};\n\n");
        }
        // Function to write sample data to file
        void write_sample_data(FILE* output, TransientSample* sample) {
            fprintf(output, "\t\t//%s\n\t\t {\n\t\t\t", sample->name);
            for (int i = 0; i < sample->length; i++) {
                fprintf(output, "0x%02X", (unsigned char)sample->data[i]);
                if (i < sample->length - 1) fprintf(output, ", ");
                if ((i + 1) % 16 == 0 && i < sample->length - 1) {
                    fprintf(output, "\n\t\t\t");
                }
            }
            // Pad with zeros if needed
            for (int i = sample->length; i < MAX_SAMPLES; i++) {
                fprintf(output, ", 0x00");
                if ((i + 1) % 16 == 0 && i < MAX_SAMPLES - 1) {
                    fprintf(output, "\n\t\t\t");
                }
            }
            fprintf(output, "\n\t\t}");
        } 
    };
    }}}
#endif