#pragma once
#include <juce_core/juce_core.h>

#include <cmath>
#include <mutex>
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
        std::lock_guard<std::mutex> lock(sessionMutex);
        try
        {
            std::wstring widePath = modelFile.getFullPathName().toWideCharPointer();
            auto newSession = std::make_unique<Ort::Session>(*env, widePath.c_str(), sessionOptions);

            Ort::AllocatorWithDefaultOptions allocator;
            inputNames.clear();
            outputNames.clear();

            size_t numInputs = newSession->GetInputCount();
            for (size_t i = 0; i < numInputs; ++i)
            {
                auto name = newSession->GetInputNameAllocated(i, allocator);
                inputNames.emplace_back(name.get());
            }

            size_t numOutputs = newSession->GetOutputCount();
            for (size_t i = 0; i < numOutputs; ++i)
            {
                auto name = newSession->GetOutputNameAllocated(i, allocator);
                outputNames.emplace_back(name.get());
            }

            session = std::move(newSession);
            modelLoaded = true;
            loadedModelName = modelFile.getFileName();
            return true;
        }
        catch (const Ort::Exception&)
        {
            session.reset();
            inputNames.clear();
            outputNames.clear();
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

    // Menjalankan inferensi ONNX jika model ter-load & kompatibel;
    // jika belum ada model / berbeda bentuk tensor, otomatis memakai synth formant halus.
    bool processPhoneme(const std::string& phoneme,
                        float pitchHz,
                        float* outputBuffer,
                        int numSamples,
                        double sampleRate)
    {
        if (outputBuffer == nullptr || numSamples <= 0 || sampleRate <= 0.0)
            return false;

#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
        if (modelLoaded && sessionMutex.try_lock())
        {
            bool inferred = false;
            try
            {
                if (session && !inputNames.empty() && !outputNames.empty())
                {
                    std::vector<const char*> inNames;
                    for (const auto& s : inputNames) inNames.push_back(s.c_str());

                    std::vector<const char*> outNames;
                    for (const auto& s : outputNames) outNames.push_back(s.c_str());

                    // Input dasar: pitchHz & durasi sampel dalam bentuk tensor float [1, 2]
                    std::vector<float> inputData = { pitchHz, static_cast<float>(numSamples / sampleRate) };
                    std::vector<int64_t> inputShape = { 1, static_cast<int64_t>(inputData.size()) };

                    Ort::MemoryInfo memInfo = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
                    Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
                        memInfo, inputData.data(), inputData.size(), inputShape.data(), inputShape.size());

                    auto outputs = session->Run(
                        Ort::RunOptions{ nullptr },
                        inNames.data(), &inputTensor, 1,
                        outNames.data(), 1);

                    if (!outputs.empty() && outputs[0].IsTensor())
                    {
                        auto info = outputs[0].GetTensorTypeAndShapeInfo();
                        size_t outCount = info.GetElementCount();
                        const float* outData = outputs[0].GetTensorData<float>();

                        if (outData != nullptr && outCount > 0)
                        {
                            for (int i = 0; i < numSamples; ++i)
                            {
                                size_t idx = static_cast<size_t>(i) % outCount;
                                outputBuffer[i] = outData[idx];
                            }
                            inferred = true;
                        }
                    }
                }
            }
            catch (const Ort::Exception&)
            {
                inferred = false;
            }

            sessionMutex.unlock();
            if (inferred)
                return true;
        }
#endif

        // Fallback synth vokal ringan supaya tetap berbunyi mulus saat model .onnx belum ter-load
        double phaseInc = (2.0 * 3.14159265358979323846 * pitchHz) / sampleRate;
        for (int i = 0; i < numSamples; ++i)
        {
            double env = 1.0;
            if (i < 64) env = static_cast<double>(i) / 64.0;
            else if (i > numSamples - 64) env = static_cast<double>(numSamples - i) / 64.0;

            float sample = static_cast<float>(
                (0.65 * std::sin(fallbackPhase) + 0.25 * std::sin(2.0 * fallbackPhase) + 0.10 * std::sin(3.0 * fallbackPhase)) * env * 0.25
            );
            outputBuffer[i] = sample;
            fallbackPhase += phaseInc;
            if (fallbackPhase > 2.0 * 3.14159265358979323846)
                fallbackPhase -= 2.0 * 3.14159265358979323846;
        }

        juce::ignoreUnused(phoneme);
        return false;
    }

private:
    bool modelLoaded = false;
    juce::String loadedModelName = "No Model Loaded";
    double fallbackPhase = 0.0;
    std::mutex sessionMutex;

#if defined(HAS_ONNXRUNTIME) && HAS_ONNXRUNTIME == 1
    std::unique_ptr<Ort::Env> env;
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;
#endif
};
