#include "tinyml_inference.h"
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"
#include "edge-impulse-sdk/dsp/numpy.hpp"

const char* predict_accident_status(float* sensor_data, int data_length, float* out_confidence) {
    if (out_confidence) {
        *out_confidence = 0.0f;
    }

    signal_t signal;
    int err = numpy::signal_from_buffer(sensor_data, data_length, &signal);
    if (err != 0) {
        return "ERROR_SIGNAL";
    }

    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
    if (res != EI_IMPULSE_OK) {
        return "ERROR_INFERENCE";
    }

    float max_prob = 0.0f;
    const char* best_label = "UNKNOWN";

    for (size_t i = 0; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
        if (result.classification[i].value > max_prob) {
            max_prob = result.classification[i].value;
            best_label = result.classification[i].label;
        }
    }

    if (out_confidence) {
        *out_confidence = max_prob;
    }
    return best_label;
}
