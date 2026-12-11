#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

#include <streampu.hpp>
#include <pqc.hpp>

using namespace spu;
using namespace spu::module;

int main()
{
    // StreamPU Initializer provides deterministic zero-filled buffers here.
    // These are reproducibility fixtures only, never production randomness.
    module::Initializer<uint8_t> keygen_coins(64);
    module::Initializer<uint8_t> encaps_coins(32);
    module::Finalizer<uint8_t> tx_secret(32);
    module::Finalizer<uint8_t> rx_secret(32);

    module::MLKEM_KeyGen keygen;
    module::MLKEM_Encaps encaps;
    module::MLKEM_Decaps decaps;

    keygen_coins["initialize::out"] = keygen["mlkem_keygen::coins"];
    keygen["mlkem_keygen::encapsulation_key"] =
        encaps["mlkem_encaps::encapsulation_key"];
    keygen["mlkem_keygen::decapsulation_key"] =
        decaps["mlkem_decaps::decapsulation_key"];
    encaps_coins["initialize::out"] = encaps["mlkem_encaps::coins"];
    encaps["mlkem_encaps::ciphertext"] = decaps["mlkem_decaps::ciphertext"];
    encaps["mlkem_encaps::shared_secret"] = tx_secret["finalize::in"];
    decaps["mlkem_decaps::shared_secret"] = rx_secret["finalize::in"];

    std::vector<runtime::Task*> first = {
        &keygen_coins("initialize"),
        &encaps_coins("initialize")
    };
    runtime::Sequence sequence(first);
    sequence.exec_seq();

    const std::vector<uint8_t>& tx = tx_secret.get_final_data()[0];
    const std::vector<uint8_t>& rx = rx_secret.get_final_data()[0];
    const bool success = tx.size() == 32 && rx.size() == 32 &&
                         std::equal(tx.begin(), tx.end(), rx.begin());

    std::cout << "ML-KEM-768 StreamPU KeyGen -> Encaps -> Decaps: "
              << (success ? "PASS" : "FAIL") << std::endl;
    return success ? 0 : 1;
}
