#include "fm_voice.hpp"
#include "wav_writer.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
constexpr int kOperatorCount = 4;

std::string ToLower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

bool ParseFloat(const std::string& token, float& value)
{
    try
    {
        std::size_t pos = 0;
        value = std::stof(token, &pos);
        return pos == token.size() && std::isfinite(value);
    }
    catch(const std::exception&)
    {
        return false;
    }
}

bool ParseInt(const std::string& token, int& value)
{
    try
    {
        std::size_t pos = 0;
        value = std::stoi(token, &pos);
        return pos == token.size();
    }
    catch(const std::exception&)
    {
        return false;
    }
}

bool ParseBool(const std::string& token, bool& value)
{
    const std::string lower = ToLower(token);
    if(lower == "1" || lower == "true" || lower == "on" || lower == "yes")
    {
        value = true;
        return true;
    }
    if(lower == "0" || lower == "false" || lower == "off" || lower == "no")
    {
        value = false;
        return true;
    }
    return false;
}

std::string FormatFloat(float value)
{
    std::ostringstream out;
    out << std::fixed << std::setprecision(4) << value;
    return out.str();
}

void PrintUsage(const char* program)
{
    std::cout
        << "Usage: " << program << " [options]\n"
        << "\n"
        << "Options:\n"
        << "  --script <file>   run commands from a file, then exit\n"
        << "  --preset <file>   load commands, then enter interactive mode\n"
        << "  --out <file>      default WAV path (default: output.wav)\n"
        << "  --seconds <n>     default render length (default: 5)\n"
        << "  --rate <hz>       sample rate (default: 48000)\n"
        << "  --quiet           suppress parameter-change messages\n"
        << "  --help            show this help\n"
        << "\n"
        << "Without --script the program starts interactively; --preset loads a file first.\n"
        << "Type 'help' for interactive commands.\n";
}

void PrintHelp()
{
    std::cout
        << "Commands:\n"
        << "  note <hz>              start a note\n"
        << "  off                    stop the note\n"
        << "  ratio <op> <value>     frequency ratio, op 0..3\n"
        << "  fixed <op> <hz>        fixed frequency, op 0..3\n"
        << "  usefixed <op> <0|1>    select fixed frequency\n"
        << "  level <op> <value>     carrier amplitude / modulator index\n"
        << "  volume <value>         voice volume\n"
        << "  show                   print current parameters\n"
        << "  preset <file>          load a preset into the current session\n"
        << "  render [seconds] [file] render to WAV\n"
        << "  play [file]            play the last rendered WAV\n"
        << "  help                   show this help\n"
        << "  quit                   exit\n"
        << "\n"
        << "Temporary chain: op3 -> op2 -> op1 -> op0 (carrier).\n"
        << "Operator indices are 0..3.\n";
}
}

class FmEmulator {
public:
    FmEmulator(float sampleRate, float defaultSeconds, std::string defaultOutput, bool quiet)
        : sampleRate_(sampleRate),
          defaultSeconds_(defaultSeconds),
          defaultOutput_(defaultOutput),
          quiet_(quiet)
    {
        voice_.Init(sampleRate_);
        ApplyDefaultPatch();
        voice_.NoteOn(220.0f);
        noteHz_ = 220.0f;
        noteOn_ = true;
        std::cout << std::fixed << std::setprecision(4);
    }

    bool RunScript(const std::string& path)
    {
        return RunFile(path, true);
    }

    bool LoadPreset(const std::string& path)
    {
        if(!RunFile(path, false))
            return false;

        Print("loaded preset: " + path);
        PrintState();
        return true;
    }

    void RunInteractive()
    {
        PrintHelp();
        PrintState();

        std::string line;
        while(true)
        {
            std::cout << "fm> " << std::flush;
            if(!std::getline(std::cin, line))
                break;

            bool shouldQuit = false;
            Execute(line, shouldQuit);
            if(shouldQuit)
                break;
        }
        std::cout << "\n";
    }

private:
    bool RunFile(const std::string& path, bool echo)
    {
        std::ifstream input(path);
        if(!input)
        {
            Error("cannot open file: " + path);
            return false;
        }

        std::string line;
        int lineNumber = 0;
        while(std::getline(input, line))
        {
            ++lineNumber;
            if(echo && !quiet_)
                std::cout << "> " << line << "\n";

            bool shouldQuit = false;
            if(!Execute(line, shouldQuit))
            {
                Error("error at " + path + ":" + std::to_string(lineNumber));
                return false;
            }
            if(shouldQuit)
                break;
        }
        return true;
    }

    void ApplyDefaultPatch()
    {
        voice_.SetVolume(0.5f);

        voice_.GetOperator(0).SetRatio(1.0f);
        voice_.GetOperator(0).SetLevel(0.5f);
        voice_.GetOperator(1).SetRatio(2.0f);
        voice_.GetOperator(1).SetLevel(0.75f);
        voice_.GetOperator(2).SetRatio(3.0f);
        voice_.GetOperator(2).SetLevel(0.5f);
        voice_.GetOperator(3).SetRatio(1.0f);
        voice_.GetOperator(3).SetLevel(0.25f);
    }

    bool Execute(const std::string& line, bool& shouldQuit)
    {
        shouldQuit = false;

        std::istringstream stream(line);
        std::string command;
        if(!(stream >> command))
            return true;

        command = ToLower(command);
        if(!command.empty() && command[0] == '#')
            return true;

        if(command == "help")
        {
            PrintHelp();
            return true;
        }
        if(command == "quit" || command == "exit")
        {
            shouldQuit = true;
            return true;
        }
        if(command == "show")
        {
            PrintState();
            return true;
        }
        if(command == "preset")
        {
            std::string path;
            if(!(stream >> path))
            {
                Error("usage: preset <file>");
                return false;
            }
            return LoadPreset(path);
        }
        if(command == "note")
        {
            std::string token;
            float hz = 0.0f;
            if(!(stream >> token) || !ParseFloat(token, hz) || hz <= 0.0f)
            {
                Error("usage: note <hz > 0>");
                return false;
            }
            voice_.NoteOn(hz);
            noteHz_ = hz;
            noteOn_ = true;
            Print("note = " + FormatFloat(hz) + " Hz");
            return true;
        }
        if(command == "off")
        {
            voice_.NoteOff();
            noteOn_ = false;
            Print("note = off");
            return true;
        }
        if(command == "ratio")
            return SetRatio(stream);
        if(command == "fixed")
            return SetFixedHz(stream);
        if(command == "usefixed")
            return SetUseFixed(stream);
        if(command == "level")
            return SetLevel(stream);
        if(command == "volume")
            return SetVolume(stream);
        if(command == "render")
            return RenderCommand(stream);
        if(command == "play")
            return PlayCommand(stream);

        Error("unknown command '" + command + "' (type 'help')");
        return false;
    }

    bool SetRatio(std::istringstream& stream)
    {
        int index = 0;
        std::string token;
        float value = 0.0f;
        if(!ParseOperator(stream, index) || !(stream >> token)
           || !ParseFloat(token, value) || value < 0.0f)
        {
            Error("usage: ratio <op 0..3> <value >= 0>");
            return false;
        }
        voice_.GetOperator(index).SetRatio(value);
        Print("op" + std::to_string(index) + " ratio = " + FormatFloat(value));
        return true;
    }

    bool SetFixedHz(std::istringstream& stream)
    {
        int index = 0;
        std::string token;
        float value = 0.0f;
        if(!ParseOperator(stream, index) || !(stream >> token)
           || !ParseFloat(token, value) || value < 0.0f)
        {
            Error("usage: fixed <op 0..3> <hz >= 0>");
            return false;
        }
        voice_.GetOperator(index).SetFixedHz(value);
        Print("op" + std::to_string(index) + " fixedHz = " + FormatFloat(value));
        return true;
    }

    bool SetUseFixed(std::istringstream& stream)
    {
        int index = 0;
        std::string token;
        bool value = false;
        if(!ParseOperator(stream, index) || !(stream >> token) || !ParseBool(token, value))
        {
            Error("usage: usefixed <op 0..3> <0|1>");
            return false;
        }
        voice_.GetOperator(index).SetUseFixed(value);
        Print("op" + std::to_string(index) + " useFixed = " + (value ? "1" : "0"));
        return true;
    }

    bool SetLevel(std::istringstream& stream)
    {
        int index = 0;
        std::string token;
        float value = 0.0f;
        if(!ParseOperator(stream, index) || !(stream >> token)
           || !ParseFloat(token, value) || value < 0.0f)
        {
            Error("usage: level <op 0..3> <value >= 0>");
            return false;
        }
        voice_.GetOperator(index).SetLevel(value);
        Print("op" + std::to_string(index) + " level = " + FormatFloat(value));
        return true;
    }

    bool SetVolume(std::istringstream& stream)
    {
        std::string token;
        float value = 0.0f;
        if(!(stream >> token) || !ParseFloat(token, value) || value < 0.0f)
        {
            Error("usage: volume <value >= 0>");
            return false;
        }
        voice_.SetVolume(value);
        Print("volume = " + FormatFloat(value));
        return true;
    }

    bool RenderCommand(std::istringstream& stream)
    {
        float seconds = defaultSeconds_;
        std::string path = defaultOutput_;
        std::string token;

        if(stream >> token)
        {
            float parsed = 0.0f;
            if(ParseFloat(token, parsed))
                seconds = parsed;
            else
                path = token;

            if(stream >> token)
                path = token;
        }

        std::string extra;
        if(stream >> extra)
        {
            Error("usage: render [seconds] [file]");
            return false;
        }

        if(seconds <= 0.0f || seconds > 60.0f)
        {
            Error("render seconds must be in (0, 60]");
            return false;
        }
        if(path.empty())
        {
            Error("render output path is empty");
            return false;
        }

        return Render(seconds, path);
    }

    bool Render(float seconds, const std::string& path)
    {
        const uint32_t frames = static_cast<uint32_t>(seconds * sampleRate_);
        std::vector<float> output;
        output.reserve(static_cast<std::size_t>(frames) * 2);

        float peak = 0.0f;
        double sumSquares = 0.0;
        int zeroCrossings = 0;
        float previous = 0.0f;
        bool havePrevious = false;

        for(uint32_t i = 0; i < frames; ++i)
        {
            const float sample = voice_.Process();
            peak = std::max(peak, std::fabs(sample));
            sumSquares += static_cast<double>(sample) * sample;

            if(havePrevious
               && ((previous < 0.0f && sample >= 0.0f)
                   || (previous >= 0.0f && sample < 0.0f)))
            {
                ++zeroCrossings;
            }
            previous = sample;
            havePrevious = true;

            output.push_back(sample);
            output.push_back(sample);
        }

        WriteWav(path.c_str(), output, static_cast<uint32_t>(sampleRate_));

        lastRendered_ = path;
        const double rms = frames > 0 ? std::sqrt(sumSquares / frames) : 0.0;

        if(!noteOn_)
            Print("warning: voice is off; rendered silence");

        std::cout << "rendered " << frames << " frames to " << path << "\n"
                  << "  peak: " << peak << "\n"
                  << "  rms:  " << rms << "\n"
                  << "  zero crossings: " << zeroCrossings << "\n";
        return true;
    }

    bool PlayCommand(std::istringstream& stream)
    {
        std::string path;
        if(!(stream >> path))
            path = lastRendered_;

        if(path.empty())
        {
            Error("no rendered file yet; use 'render' first or pass a path");
            return false;
        }
        if(path.find('"') != std::string::npos)
        {
            Error("play path must not contain quotes");
            return false;
        }

        if(!Play(path))
        {
            Error("could not play '" + path + "' (tried aplay and ffplay)");
            return false;
        }
        return true;
    }

    bool Play(const std::string& path) const
    {
        const std::string quoted = "\"" + path + "\"";
        const std::string aplay = "aplay -q " + quoted + " >/dev/null 2>&1";
        if(std::system(aplay.c_str()) == 0)
            return true;

        const std::string ffplay = "ffplay -nodisp -autoexit -loglevel quiet "
                                   + quoted + " >/dev/null 2>&1";
        return std::system(ffplay.c_str()) == 0;
    }

    bool ParseOperator(std::istringstream& stream, int& index) const
    {
        std::string token;
        if(!(stream >> token) || !ParseInt(token, index))
            return false;
        return index >= 0 && index < kOperatorCount;
    }

    void PrintState()
    {
        std::cout << "sample rate: " << sampleRate_ << "\n";
        if(noteOn_)
            std::cout << "note: " << noteHz_ << " Hz\n";
        else
            std::cout << "note: off\n";
        std::cout << "volume: " << voice_.GetVolume() << "\n";

        for(int i = 0; i < kOperatorCount; ++i)
        {
            const Operator& op = voice_.GetOperator(i);
            std::cout << "op" << i
                      << ": ratio=" << op.GetRatio()
                      << " fixedHz=" << op.GetFixedHz()
                      << " useFixed=" << (op.GetUseFixed() ? 1 : 0)
                      << " level=" << op.GetLevel() << "\n";
        }
    }

    void Print(const std::string& message) const
    {
        if(!quiet_)
            std::cout << message << "\n";
    }

    void Error(const std::string& message) const
    {
        std::cerr << "error: " << message << "\n";
    }

    FMVoice voice_;
    float sampleRate_ = 48000.0f;
    float defaultSeconds_ = 5.0f;
    std::string defaultOutput_ = "output.wav";
    std::string lastRendered_;
    float noteHz_ = 220.0f;
    bool noteOn_ = false;
    bool quiet_ = false;
};

int main(int argc, char** argv)
{
    float sampleRate = 48000.0f;
    float seconds = 5.0f;
    std::string output = "output.wav";
    std::string script;
    std::string preset;
    bool quiet = false;

    for(int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if(arg == "--help" || arg == "-h")
        {
            PrintUsage(argv[0]);
            return 0;
        }
        if(arg == "--quiet")
        {
            quiet = true;
            continue;
        }
        if(arg == "--script" || arg == "--preset" || arg == "--out"
           || arg == "--seconds" || arg == "--rate")
        {
            if(i + 1 >= argc)
            {
                std::cerr << "error: " << arg << " expects a value\n";
                return 1;
            }
            const std::string value = argv[++i];
            if(arg == "--script")
            {
                script = value;
            }
            else if(arg == "--preset")
            {
                preset = value;
            }
            else if(arg == "--out")
            {
                output = value;
            }
            else if(arg == "--seconds")
            {
                if(!ParseFloat(value, seconds) || seconds <= 0.0f)
                {
                    std::cerr << "error: invalid --seconds value\n";
                    return 1;
                }
            }
            else
            {
                if(!ParseFloat(value, sampleRate) || sampleRate <= 0.0f)
                {
                    std::cerr << "error: invalid --rate value\n";
                    return 1;
                }
            }
            continue;
        }

        std::cerr << "error: unknown option " << arg << "\n";
        PrintUsage(argv[0]);
        return 1;
    }

    FmEmulator emulator(sampleRate, seconds, output, quiet);

    if(!preset.empty() && !emulator.LoadPreset(preset))
        return 1;
    if(!script.empty())
        return emulator.RunScript(script) ? 0 : 1;

    emulator.RunInteractive();
    return 0;
}
