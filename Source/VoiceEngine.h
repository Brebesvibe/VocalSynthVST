#pragma once
#include <juce_core/juce_core.h>

#include <string>
#include <vector>

#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
#include <onnxruntime_cxx_api.h>
#endif

class VoiceEngine
{
public:
    VoiceEngine()
    {
#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
        env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "VocalSynthVST");
        sessionOptions.SetIntraOpNumThreads(1);
        sessionOptions.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
#endif
    }

    bool loadModel(const juce::File& modelFile)
    {
        if (!modelFile.existsAsFile())
            return false;

#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
        try
        {
            std::wstring widePath = modelFile.getFullPathName().toWideCharPointer();
            session = std::make_unique<Ort::Session>(*env, widePath.c_str(), sessionOptions);
            modelLoaded = true;
            loadedModelName = modelFile.getFileName();
            return true;
        }
        catch (const Ort::Exception&)
        {
            modelLoaded = false;
            loadedModelName = "Load Error";
            return false;
        }
#else
        modelLoaded = false;
        loadedModelName = "ONNX Disabled";
        return false;
#endif
    }

    bool isModelLoaded() const { return modelLoaded; }
    juce::String getLoadedModelName() const { return loadedModelName; }

    // Placeholder inference bridge (siap diisi tensor input/output sesuai model .onnx yang dipakai)
    void processPhoneme(const std::string& phoneme, float pitchHz, float* outputBuffer, int numSamples, double sampleRate)
    {
        juce::ignoreUnused(phoneme, pitchHz, outputBuffer, numSamples, sampleRate);
    }

private:
    bool modelLoaded = false;
    juce::String loadedModelName = "No Model Loaded";

#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
    std::unique_ptr<Ort::Env> env;
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
#endif
};
