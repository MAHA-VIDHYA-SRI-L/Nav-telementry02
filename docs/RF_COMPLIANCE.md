# Indian RF compliance notes

## Hardware band compatibility

The Ai-Thinker Ra-02 uses SX1278 and is specified for **410–525 MHz**. It cannot tune to 865–868 MHz. The sketches therefore do not select 865 MHz. See the [Ai-Thinker Ra-02 product page](https://docs.ai-thinker.com/en/Ra-02/index.html) for the module range. Semtech likewise lists SX1278 for 137–525 MHz ([SX1278 product page](https://www.semtech.com/products/wireless-rf/lora-connect/sx1278)).

## Current WPC rules checked

The Department of Telecommunications/WPC Gazette notification **G.S.R. 347(E), 9 May 2022** covers 433.05–434.79 MHz. Its Table lists, among other conditions, a row permitting **10 mW ERP** with **duty cycle <= 10%**, modulation/occupied bandwidth not specified in that row, and EN 300 220. Rule 5 requires equipment type approval and the respective EN compliance. This is the likely band/rule family for Ra-02 in India; it is not blanket approval for any assembled telemetry system. Review the official [DoT Gazette PDF for G.S.R. 347(E)](https://www.eservices.dot.gov.in/sites/default/files/circular-notifications/the-use-of-low-power-radio-frequency-devices-in-the-frequency-band-433.05-to-434.79-mhz-exemption-from-license-rules-2022.pdf) and confirm that the exact device/application qualifies.

The separate WPC **G.S.R. 853(E), 10 December 2021**, for 865–868 MHz includes a 25 mW ERP / 1% duty-cycle telemetry row whose FHSS condition requires at least 58 hop channels and <=50 kHz occupied bandwidth. It also has a 500 mW ERP data-acquisition row requiring adaptive power control and <=2.5% duty cycle for non-access-point devices. Neither condition turns the Ra-02 into an 865 MHz radio, and this firmware does not implement FHSS or adaptive power control. See the [official DoT Gazette PDF containing G.S.R. 853(E)](https://www.dot.gov.in/static/uploads/2025/07/84f33f09e137fa81930f44bcd5f2d238.pdf).

## Firmware defaults and limits

Both sketches default to **433.92 MHz**, within the Ra-02 tuning range and the frequency range named in G.S.R. 347(E). The transmitter requests **2 dBm conducted output** and has a software airtime budget of **6 seconds per rolling 60 seconds** (10%). These are development guardrails, not proof of compliance. ERP includes antenna gain and losses; verify output and antenna system. The selected channel, emission bandwidth, actual ERP, device classification, and type approval must be confirmed for the built equipment before RF transmission. Do not raise power to the module's maximum just because it can.

Official notifications state operation is shared/non-interference/non-protection and specify equipment type approval. Rules and approvals can change; check current official notices and obtain competent WPC guidance for the intended rocket telemetry use before operating.
