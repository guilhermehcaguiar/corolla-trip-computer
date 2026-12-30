#pragma once

namespace corolla {

// Level inputs: illumination and the two buttons (active low, internal pull-up).
class DigitalInputs {
public:
    void begin();
    bool illuminationOn() const;
    bool leftPressed() const;
    bool rightPressed() const;
};

}  // namespace corolla
