#pragma once

#include "Combo.h"
#include "NoteJudgement.h"
#include "Score.h"
#include "ScoringPolicy.h"

#include <memory>
#include <stdexcept>
#include <utility>

namespace rhythm {

class NoteJudge {
    public:
        NoteJudge(std::shared_ptr<const NoteJudgement> judgement, std::shared_ptr<const ScoringPolicy> scoring) : judgement_(std::move(judgement)), scoring_(std::move(scoring))
        {
            if(!judgement_ || !scoring_) {
                throw std::invalid_argument("NoteJudge requires judgement and scoring policies");
            }
        }

        Judgement resolve(int scheduledTimeMs, int inputTimeMs, Score& score, Combo& combo) const
        {
            const long long difference = static_cast<long long>(inputTimeMs) - scheduledTimeMs;

            if (difference > 2147483647LL) {
                return resolveDifference(2147483647, score, combo);
            }

            if (difference < -2147483648LL) {
                return resolveDifference(-2147483647 - 1, score, combo);
            }

            return resolveDifference(static_cast<int>(difference), score, combo);
        }

        Judgement resolveDifference(int timingDiffMs, Score& score, Combo& combo) const
        {
            const Judgement result = judgement_->judge(timingDiffMs);

            score.add(scoring_->pointsFor(result));

            if(result == Judgement::Miss) {
                combo.reset();
            }
            else {
                combo.registerHit();
            }

            return result;
        }

    private:
        std::shared_ptr<const NoteJudgement> judgement_;
        std::shared_ptr<const ScoringPolicy> scoring_;
};

} // namespace rhythm