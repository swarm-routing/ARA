// Copyright (c) 2026 Daniel Joppi (https://github.com/swarm-routing)
// SPDX-License-Identifier: MIT OR GPL-2.0-only
//
// ARA's core test functions. Each records its failures in the Checker; the
// runners (run-core-tests.cc, and the ns-3 suite once ns3/ exists) report them.
#ifndef ARA_CORE_TESTS_H
#define ARA_CORE_TESTS_H

#include "ara-test-support.h"

#include <span>

namespace ara::core::test {

void TestAntRoundtrip(Checker& c);
void TestAntGoldenBytes(Checker& c);
void TestAntDecoderFailsClosed(Checker& c);
void TestAntFuzz(Checker& c);
void TestFantRelay(Checker& c);
void TestFantDuplicatesAndTtl(Checker& c);
void TestDestinationAnswers(Checker& c);
void TestBantRelay(Checker& c);
void TestEvaporation(Checker& c);
void TestNextHopChoice(Checker& c);
void TestRetryOnlyWithDemand(Checker& c);
void TestRetryLimitAndDoubling(Checker& c);
void TestBufferHoldsDuringDiscovery(Checker& c);
void TestBufferGivesUpWithTheDiscovery(Checker& c);
void TestHistoryCap(Checker& c);
void TestHistoryLifetime(Checker& c);
void TestDiscoveryOnALine(Checker& c);
void TestDeterminism(Checker& c);
void TestDataReinforcement(Checker& c);
void TestDataKeepsTrailsAlive(Checker& c);
void TestObserverCallbacks(Checker& c);
void TestObserverIsReadOnly(Checker& c);
void TestObserverMayCallBack(Checker& c);
void TestDuplicateData(Checker& c);
void TestFailureTakesAnotherLink(Checker& c);
void TestFailureBacktracks(Checker& c);
void TestFailureAtSourceRediscovers(Checker& c);
void TestBacktrackOnADiamond(Checker& c);
void TestNoTrailAtARelay(Checker& c);
void TestNoTrailBacktracksToTheSource(Checker& c);
void TestStatisticalShares(Checker& c);
void TestStatisticalLeavesOutThePreviousHop(Checker& c);
void TestStatisticalOffIsUnchanged(Checker& c);
void TestStatisticalDeterminism(Checker& c);
void TestFloodedBantOnADiamond(Checker& c);
void TestFloodedBantRelay(Checker& c);
void TestOneRetryAtARelay(Checker& c);
void TestOneRetryAtTheSourceAndEviction(Checker& c);
void TestResetForgetsEverything(Checker& c);
void TestLazyDecayAgreesWithEager(Checker& c);
void TestLazyDecayExpiresAtTheThreshold(Checker& c);
void TestLazyDecayReclaimsUnreadEntries(Checker& c);
void TestMinimumPheromoneHoldsTheFloor(Checker& c);
void TestMinimumPheromoneDepositsAndTies(Checker& c);
void TestMinimumPheromoneFailureAndBound(Checker& c);
void TestMinimumPheromoneDeterminism(Checker& c);
void TestDeterministicMathDefaultIsOn(Checker& c);
void TestDeterministicMathEvaporationGolden(Checker& c);
void TestDeterministicMathReadersAgree(Checker& c);
void TestDeterministicMathStatisticalDraw(Checker& c);
void TestConstReadersWriteNothing(Checker& c);
void TestConstReadersValues(Checker& c);
void TestAnsweredDiscoveryCancelsItsTimeout(Checker& c);
void TestResetCancelsTimeouts(Checker& c);
void TestResetDropsPendingRelays(Checker& c);
void TestDataAsFantAtTheSource(Checker& c);
void TestDataAsFantPrecedenceAndOff(Checker& c);

struct NamedTest {
    const char* name;
    void (*run)(Checker&);
};

/// Every core test, in a fixed order.
std::span<const NamedTest> AllTests();

}  // namespace ara::core::test

#endif  // ARA_CORE_TESTS_H
