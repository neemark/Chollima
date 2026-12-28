#pragma once
#include <array>
// Echo displacement sampled from the original 45-degree silver preview.
// The travelling sine is evaluated separately, as it is in live Echo.
namespace metal {
inline constexpr std::array<float,32> trace{
    .082947f,.026510f,-.034105f,-.088027f,-.129364f,-.155599f,-.178114f,.209770f,
    .208568f,.196380f,.177079f,.150126f,-.138943f,-.105252f,-.052794f,.007078f,
    .065668f,.113814f,.146537f,.172098f,-.176457f,-.152129f,-.108164f,-.051580f,
    .011518f,.071833f,.120408f,.153812f,.180171f,-.180752f,-.162663f,-.127078f
};
inline float phase[3]{};
}
