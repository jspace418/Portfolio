#pragma once

#include <memory>

namespace rhythm {

class GameState;

enum class SessionStatus {
    Preparing,
    Playing,
    Paused,
    Finished
};

class GameState {
    public:
        virtual ~GameState() = default;

        virtual SessionStatus status() const noexcept = 0;

        virtual std::unique_ptr<GameState> start() const = 0;
        virtual std::unique_ptr<GameState> pause() const = 0;
        virtual std::unique_ptr<GameState> resume() const = 0;
        virtual std::unique_ptr<GameState> finish() const = 0;
};

class PreparingState final : public GameState {
    public:
        SessionStatus status() const noexcept override
        {
            return SessionStatus::Preparing;
        }

        std::unique_ptr<GameState> start() const override;
        std::unique_ptr<GameState> pause() const override;
        std::unique_ptr<GameState> resume() const override;
        std::unique_ptr<GameState> finish() const override;
};

class PlayingState final : public GameState {
    public:
        SessionStatus status() const noexcept override
        {
            return SessionStatus::Playing;
        }

        std::unique_ptr<GameState> start() const override;
        std::unique_ptr<GameState> pause() const override;
        std::unique_ptr<GameState> resume() const override;
        std::unique_ptr<GameState> finish() const override;
};

class PausedState final : public GameState {
    public:
        SessionStatus status() const noexcept override
        {
            return SessionStatus::Paused;
        }

        std::unique_ptr<GameState> start() const override;
        std::unique_ptr<GameState> pause() const override;
        std::unique_ptr<GameState> resume() const override;
        std::unique_ptr<GameState> finish() const override;
};

class FinishedState final : public GameState {
    public:
        SessionStatus status() const noexcept override
        {
            return SessionStatus::Finished;
        }

        std::unique_ptr<GameState> start() const override;
        std::unique_ptr<GameState> pause() const override;
        std::unique_ptr<GameState> resume() const override;
        std::unique_ptr<GameState> finish() const override;
};

// Transitions

// Preparing
inline std::unique_ptr<GameState> PreparingState::start() const
{
    return std::make_unique<PlayingState>();
}

inline std::unique_ptr<GameState> PreparingState::pause() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PreparingState::resume() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PreparingState::finish() const
{
    return nullptr;
}

// Playing
inline std::unique_ptr<GameState> PlayingState::start() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PlayingState::pause() const
{
    return std::make_unique<PausedState>();
}

inline std::unique_ptr<GameState> PlayingState::resume() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PlayingState::finish() const
{
    return std::make_unique<FinishedState>();
}

// Paused
inline std::unique_ptr<GameState> PausedState::start() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PausedState::pause() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> PausedState::resume() const
{
    return std::make_unique<PlayingState>();
}

inline std::unique_ptr<GameState> PausedState::finish() const
{
    return std::make_unique<FinishedState>();
}

// Finished
inline std::unique_ptr<GameState> FinishedState::start() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> FinishedState::pause() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> FinishedState::resume() const
{
    return nullptr;
}

inline std::unique_ptr<GameState> FinishedState::finish() const
{
    return nullptr;
}


} // namespace rhythm