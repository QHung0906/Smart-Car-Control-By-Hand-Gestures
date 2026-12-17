#ifndef TINYML_INFERENCE_H
#define TINYML_INFERENCE_H

#define TINYML_WINDOW_SIZE 100

/**
 * Predicts car collision/motion state ("normal", "crash", "stuck")
 * from a 100-sample window of VL53L0X distance readings in millimeters.
 */
const char* predict_accident_status(float* sensor_data, int data_length, float* out_confidence = nullptr);

#endif
