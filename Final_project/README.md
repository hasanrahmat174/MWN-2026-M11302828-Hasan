# Analysis of PHY Data Rate Variations on QoS in IEEE 802.11e WLANs Using NS-3

**Research topic:** IEEE 802.11e EDCA wireless performance study  
**Author:** Rahmat Munir Hasan  
**Student ID:** M11302828

---

## Abstract

This project studies how changes in the physical-layer (PHY) data rate affect Quality of Service (QoS) in an IEEE 802.11g wireless LAN using IEEE 802.11e Enhanced Distributed Channel Access (EDCA). A discrete-event simulation in ns-3 models four concurrently active traffic classes—Voice (AC_VO), Video (AC_VI), Best Effort (AC_BE), and Background (AC_BK)—sharing a 2.4 GHz channel.

The PHY rates considered are 6, 12, 24, and 54 Mbps. The offered source rate is swept from 0 to 12,000 Kbps per station, giving an aggregate offered load of up to 48 Mbps across four stations. UDP packet sizes of 256, 512, 1024, and 1472 bytes are considered, with 512 bytes identified as the baseline. FlowMonitor-derived throughput, mean end-to-end delay, mean jitter, and packet loss are used to evaluate QoS.

The presentation's plotted results illustrate the effects of PHY capacity and EDCA priority under increasing offered load. In general, the lower PHY-rate cases reach saturation earlier, while the higher-priority access categories are better protected than Best Effort and Background traffic. Exact numerical thresholds should be calculated from the original CSV/XML outputs rather than estimated from plot images.

## 1. Introduction

Wireless LANs often carry heterogeneous applications simultaneously. Voice and video are sensitive to delay, jitter, and packet loss, whereas Best Effort and Background traffic can generally tolerate weaker service. When all traffic classes share one radio channel, their performance depends on both PHY transmission capacity and MAC-layer contention.

IEEE 802.11e introduces QoS support through EDCA. EDCA differentiates access categories using parameters such as Arbitration Inter-Frame Space Number (AIFSN), minimum and maximum contention windows (CWmin and CWmax), and Transmission Opportunity (TXOP). These parameters influence the probability and timing of channel access, but they do not create additional physical channel capacity.

A low PHY data rate increases airtime for transmitting a given frame. As offered load increases, longer airtime and contention can contribute to queue buildup, delay, jitter, and packet loss. This study evaluates these effects for four EDCA access categories and four ERP-OFDM PHY rates.

## 2. Research Problem and Motivation

The simulated WLAN carries four traffic classes concurrently over a shared 2.4 GHz channel. The main issues investigated are:

- **Channel saturation:** lower PHY rates require more airtime and may reach congestion at lower offered loads.
- **Real-time QoS degradation:** increasing contention and queueing can increase voice and video delay and jitter.
- **Priority differentiation:** EDCA gives AC_VO and AC_VI more favorable channel-access parameters than AC_BE and AC_BK.
- **Lower-priority degradation:** Best Effort and Background traffic may experience high delay or packet loss when higher-priority traffic competes for the medium.

The study is relevant to WLAN capacity planning, QoS evaluation, and understanding the trade-off between real-time service protection and fairness among access categories.

## 3. Objectives

1. Compare WLAN throughput under PHY rates of 6, 12, 24, and 54 Mbps.
2. Evaluate packet loss for AC_VO, AC_VI, AC_BE, and AC_BK as offered load changes.
3. Examine the effect of UDP packet size on mean jitter for each access category.
4. Examine mean end-to-end delay as offered load increases.
5. Characterize how EDCA prioritization affects the service received by the four traffic classes.

## 4. Simulation Environment

| Component | Configuration |
|---|---|
| Simulator | ns-3 discrete-event simulator |
| Main simulation program named in presentation | `qos-80211e-phy-sweep.cc` |
| WLAN standard | IEEE 802.11g with IEEE 802.11e QoS / WMM |
| Frequency band | 2.4 GHz |
| Channel | Channel 1 |
| Channel width | 20 MHz |
| PHY rates | ERP-OFDM: 6, 12, 24, and 54 Mbps |
| Propagation model | LogDistancePropagationLossModel |
| Path-loss exponent | 3.0 |
| Reference loss | 40.05 dB |
| Mobility | Static nodes (ConstantPositionMobilityModel) |
| Total simulation duration | 101 s |
| Active traffic interval | 5 s to 95 s (90 s) |
| Monitoring | FlowMonitor |
| Plotting | Python / Matplotlib; script named `plot_qos_phy_comparison.py` |

The presentation identifies the channel configuration as `{1, 20, BAND_2_4GHZ, 0}` and the control mode as `ErpOfdmRate6Mbps`. Transmit power is listed as 16.0 dBm.

## 5. Network Topology and Traffic Model

The network uses an infrastructure star topology with one central access point and four wireless stations. All stations are placed 5 metres from the AP on the X or Y axis.

| Node | Traffic class | Access category | Position (m) | ToS | UDP destination port |
|---|---|---|---:|---:|---:|
| STA 1 | Voice | AC_VO | (5, 0, 0) | `0xC0` | 5001 |
| STA 2 | Video | AC_VI | (0, 5, 0) | `0xA0` | 5002 |
| STA 3 | Best Effort | AC_BE | (-5, 0, 0) | `0x00` | 5003 |
| STA 4 | Background | AC_BK | (0, -5, 0) | `0x20` | 5004 |
| AP | Access point | — | (0, 0, 0) | — | — |

The IPv4 subnet is `10.1.1.0/24`; the AP address is shown as `10.1.1.1` in the presentation. Each station generates continuous CBR-like UDP traffic using an OnOff traffic generator during the active interval from 5 s to 95 s.

## 6. IEEE 802.11e EDCA Configuration

The EDCA settings reported in the presentation are:

| Access category | Traffic | AIFSN | CWmin | CWmax | TXOP limit |
|---|---|---:|---:|---:|---:|
| AC_VO | Voice | 2 | 3 | 7 | 1.504 ms |
| AC_VI | Video | 2 | 7 | 15 | 3.008 ms |
| AC_BE | Best Effort | 3 | 15 | 1023 | 0 (single frame) |
| AC_BK | Background | 7 | 15 | 1023 | 0 (single frame) |

Smaller AIFSN and contention-window values generally allow an access category to contend more aggressively. Therefore, AC_VO and AC_VI receive higher channel-access priority than AC_BE and AC_BK. This priority differentiation can protect real-time traffic, but it can also reduce the channel-access opportunities available to lower-priority traffic under heavy load.

## 7. Experimental Parameters

| Parameter | CLI option / setting | Values |
|---|---|---|
| Experiment mode | `--experiment` | `source` and `phy` |
| PHY rate | `--sourcePhyRateMbps` | 6, 12, 24, 54 Mbps |
| Offered load per station | `--sourceRateKbps` | 0–12,000 Kbps |
| Aggregate offered load | Derived from four stations | Up to 48,000 Kbps (48 Mbps) |
| UDP packet size | `--packetSize` | 256, 512, 1024, 1472 bytes |
| Baseline packet size | — | 512 bytes |
| Random run | `--run` | Run 1 and Run 2 |
| Seed | — | 12345, as reported |
| Traffic mapping | `OnOffHelper::Tos` | VO `0xC0`, VI `0xA0`, BE `0x00`, BK `0x20` |

The presentation states that Run 1 and Run 2 are averaged. For rigorous reproducibility, the exact seed/run-number policy and the averaging procedure should be confirmed against the simulation source code and raw result files.

## 8. QoS Metrics and Mathematical Formulation

The active measurement interval is:

\[
T_{sim}=95-5=90\;\text{s}
\]

### 8.1 Throughput

Throughput measures successfully received payload bits per second:

\[
Throughput\;(Mbps)=\frac{rxBytes\times 8}{T_{sim}\times 10^6}
\]

where `rxBytes` is the number of bytes received by the flow during the measurement interval.

### 8.2 Packet Loss Ratio

\[
Packet\ Loss\;(\%)=
\frac{txPackets-rxPackets}{txPackets}\times 100
\]

where `txPackets` and `rxPackets` are the transmitted and received packet counts, respectively. This metric represents end-to-end packet loss observed by FlowMonitor; attributing every lost packet specifically to Wi-Fi queue overflow requires additional evidence such as MAC traces and queue-drop counters.

### 8.3 Mean End-to-End Delay

\[
Mean\ Delay\;(ms)=
\frac{delaySum}{rxPackets}\times 1000
\]

`delaySum` is the accumulated end-to-end delay of received packets. It includes the effects of queueing, channel access, retransmission behaviour, and transmission time represented in the measured flow.

### 8.4 Mean Jitter

\[
Mean\ Jitter\;(ms)=
\frac{jitterSum}{rxPackets-1}\times 1000
\]

This is the average packet-to-packet delay variation as reported by FlowMonitor. It is only defined when at least two packets are received. The implementation should guard against zero or one received packet to avoid division by zero.

## 9. Simulation Workflow

1. Configure the ns-3 Wi-Fi network, PHY rate, channel, propagation model, and static node positions.
2. Configure the four EDCA access categories and map each station's traffic to its intended ToS value.
3. Install UDP traffic generators and corresponding UDP sinks.
4. Start traffic at 5 s and stop it at 95 s.
5. Run the offered-load sweep for the selected PHY rate and packet size.
6. Collect per-flow statistics using FlowMonitor and save CSV/XML outputs.
7. Capture AP traffic in PCAP files for MAC-layer inspection.
8. Repeat the experiment for the specified run settings.
9. Use Python/Matplotlib to generate throughput, packet-loss, jitter, and delay plots.
10. Compare the results across PHY rates, offered loads, packet sizes, and access categories.

## 10. Results and Discussion

The figures below are reproduced from the supplied presentation. They are qualitative visual evidence; the underlying CSV and XML datasets were not included with the presentation. Consequently, this report does not claim exact saturation points, numerical QoS guarantees, or statistically significant differences.

### 10.1 Throughput versus source rate

The four throughput figures compare the access categories at each PHY rate.

| PHY rate | Figure |
|---:|---|
| 6 Mbps | ![Throughput at 6 Mbps](figures/throughput_phy_6mbps.png) |
| 12 Mbps | ![Throughput at 12 Mbps](figures/throughput_phy_12mbps.png) |
| 24 Mbps | ![Throughput at 24 Mbps](figures/throughput_phy_24mbps.png) |
| 54 Mbps | ![Throughput at 54 Mbps](figures/throughput_phy_54mbps.png) |

**Discussion:** The plotted curves show that the relationship between offered load and received throughput depends strongly on PHY rate and access category. At lower PHY rates, throughput curves reach a plateau or show a reduction at lower offered loads, consistent with earlier channel saturation. Higher PHY rates provide more transmission capacity, although the effective throughput remains below the nominal PHY rate because of MAC/PHY overhead, contention, acknowledgements, and retransmissions. The AC_VO and AC_VI curves should be interpreted together with the loss and delay plots; a throughput plateau alone does not establish that QoS requirements are met.

### 10.2 Packet loss versus offered load

![Packet loss for AC_VO](figures/packet_loss_ac_vo.png)

![Packet loss for AC_VI](figures/packet_loss_ac_vi.png)

![Packet loss for AC_BE](figures/packet_loss_ac_be.png)

![Packet loss for AC_BK](figures/packet_loss_ac_bk.png)

**Discussion:** The figures indicate differentiated loss behaviour among the four access categories. Voice and Video generally exhibit lower loss than Best Effort and Background over portions of the tested load range, reflecting the EDCA priority configuration. At higher offered loads, loss rises as the shared channel becomes congested. The lower-priority categories show particularly pronounced loss in the plotted saturation region. Exact loss thresholds must be extracted from the CSV data.

### 10.3 Mean jitter versus packet size

![Jitter for AC_VO](figures/jitter_ac_vo.png)

![Jitter for AC_VI](figures/jitter_ac_vi.png)

![Jitter for AC_BE](figures/jitter_ac_be.png)

![Jitter for AC_BK](figures/jitter_ac_bk.png)

**Discussion:** The plotted results show that packet size affects delay variation, and that the impact differs by access category. Larger packets take longer to transmit at a fixed PHY rate and can increase airtime and contention effects. The figures show higher jitter values for some lower-priority and/or lower-PHY-rate cases. This is a qualitative interpretation; packet-size effects should be isolated by comparing runs with identical offered load and other settings.

### 10.4 Mean delay versus offered load

![Mean delay for AC_VO](figures/mean_delay_ac_vo.png)

![Mean delay for AC_VI](figures/mean_delay_ac_vi.png)

![Mean delay for AC_BE](figures/mean_delay_ac_be.png)

![Mean delay for AC_BK](figures/mean_delay_ac_bk.png)

**Discussion:** Delay increases as the network approaches saturation because packets spend more time waiting for channel access and transmission. The plotted AC_BE and AC_BK curves exhibit substantial delay growth in high-load regions. Voice and Video are comparatively protected over parts of the sweep, but their delay is not guaranteed to remain below a particular bound under every condition. A defensible QoS threshold requires numerical extraction from the original simulation output and an explicitly stated acceptance criterion.

## 11. Overall Findings

Based on the simulation design and qualitative trends visible in the supplied figures:

- PHY data rate is an important determinant of WLAN capacity and the offered load at which saturation effects become visible.
- EDCA provides differentiated channel access to Voice, Video, Best Effort, and Background traffic.
- Higher-priority access categories are comparatively protected in the plotted loss and delay results, while lower-priority traffic can suffer severe degradation under congestion.
- Packet size is relevant because it changes transmission airtime and can affect jitter.
- Throughput alone is insufficient to evaluate QoS; it must be considered together with delay, jitter, and packet loss.

These findings are limited to the topology, traffic model, PHY rates, packet sizes, and simulation assumptions described in this project. They should not be generalized to all WLAN deployments without further experiments.

## 12. Limitations and Reproducibility Notes

- The PowerPoint presentation identifies the simulation source and plotting script by filename, but the source-code files and raw CSV/XML outputs were not supplied as part of the presentation. They must be added to this repository for a fully reproducible release.
- Exact ns-3 version, compiler version, operating system, and Python package versions are not specified in the presentation. Record them in the final repository.
- The presentation reports two runs and a seed value, but the precise random-stream assignment and averaging procedure should be documented from the code.
- The figures do not provide enough information to recover precise data points reliably. Do not digitize chart pixels and present the estimates as original measurements.
- The presentation's impact slide uses the phrase “Zero-Drop Real-Time Voice” and mentions sub-millisecond latency up to 4 Mbps per station. These are not independently verifiable from the supplied chart images alone; treat them as a stated target/claim until validated against raw outputs and explicit criteria.
- FlowMonitor packet loss should not automatically be equated with Wi-Fi queue overflow. Use PCAP/MAC traces and queue-drop statistics to identify the cause of loss.
- For mean jitter, ensure `rxPackets > 1`; for packet loss, ensure `txPackets > 0`.

## 13. Suggested Repository Structure

```text
ieee80211e-qos-phy-study/
├── README.md
├── LICENSE
├── .gitignore
├── src/
│   └── qos-80211e-phy-sweep.cc
├── scripts/
│   └── plot_qos_phy_comparison.py
├── data/
│   ├── raw/
│   │   ├── *.csv
│   │   └── *.xml
│   └── processed/
├── captures/
│   └── *.pcap
├── figures/
│   ├── throughput_phy_6mbps.png
│   ├── throughput_phy_12mbps.png
│   ├── throughput_phy_24mbps.png
│   ├── throughput_phy_54mbps.png
│   ├── packet_loss_*.png
│   ├── jitter_*.png
│   └── mean_delay_*.png
└── docs/
    └── presentation.pdf
```

Only the `figures/` files are included in this report package. Add the actual source code, raw datasets, and any required configuration files before describing the repository as fully reproducible.

## 14. Running the Project

The presentation identifies these command-line options:

- `--experiment=source` for the source-rate sweep.
- `--experiment=phy` for the PHY-related experiment mode.
- `--sourcePhyRateMbps` for selecting 6, 12, 24, or 54 Mbps.
- `--sourceRateKbps` for offered load per station.
- `--packetSize` for UDP payload size.
- `--run` for the run index.

The exact complete command syntax and accepted values must be checked against the actual `qos-80211e-phy-sweep.cc` implementation. Once the source is added, a command can be documented in this form (replace values and executable name with those supported by the code):

```bash
./ns3 run "scratch/qos-80211e-phy-sweep --experiment=source --sourcePhyRateMbps=6 --sourceRateKbps=4000 --packetSize=512 --run=1"
```

Do not use this example as a guaranteed working command until verified against the program's command-line parser and the ns-3 release in use.

## 15. References

1. IEEE, *IEEE Std 802.11-2020, Wireless LAN Medium Access Control (MAC) and Physical Layer (PHY) Specifications*, 2021.
2. IEEE, *IEEE Std 802.11e-2005, Amendment: MAC Quality of Service Enhancements*, 2005.
3. ns-3 Project, [Flow Monitor — ns-3 Model Library](https://www2.nsnam.org/docs/models/html/flow-monitor.html).
4. ns-3 Project, [Wi-Fi Design Documentation](https://www2.nsnam.org/docs/models/html/wifi-design.html).
5. G. Bianchi, “Performance Analysis of the IEEE 802.11 Distributed Coordination Function,” *IEEE Journal on Selected Areas in Communications*, vol. 18, no. 3, pp. 535–547, 2000.
6. Project artifacts named in the supplied presentation: `qos-80211e-phy-sweep.cc`, `plot_qos_phy_comparison.py`, and the original NS-3 QoS presentation.

**Version note:** Verify the ns-3 documentation URLs and APIs against the exact ns-3 release used for the experiments.

---

## Acknowledgement

This repository documents the research presentation and its plotted simulation results. The report is intended to make the experiment's assumptions, topology, parameters, metrics, and qualitative findings accessible and reviewable. Numerical claims should be finalized only after the original simulation data and source code are published.
