#include <JuceHeader.h>

// Console runner for all juce::UnitTest instances registered in this binary.
// Exit code is non-zero if any test fails, so ctest reports pass/fail.
int main(int, char**) {
    juce::ScopedJuceInitialiser_GUI juceInit;

    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    runner.runAllTests();

    int numFailures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        numFailures += runner.getResult(i)->failures;

    return numFailures == 0 ? 0 : 1;
}
