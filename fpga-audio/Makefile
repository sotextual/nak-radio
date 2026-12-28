.PHONY: test wave wav volume mute clean
SIM = iverilog -g2012 -Wall

# Check the sender at three clock speeds.
test:
	for n in 2 4 5; do \
		echo "HALF_BIT=$$n"; \
		$(SIM) -Ptest_i2s.HALF_BIT=$$n -o test.vvp test_i2s.v i2s_sender.v amp_model.v && \
		vvp -n test.vvp || exit 1; \
	done

# Record every wire to i2s.vcd, to look at in a waveform viewer.
wave:
	$(SIM) -o test.vvp test_i2s.v i2s_sender.v amp_model.v
	vvp -n test.vvp +wave

# Play a tune that gets quieter. Or choose: make wav FILE=recording.wav LEVEL=102 MUTE=1
wav:
	python3 play_wav.py $(FILE) $(if $(LEVEL),--level $(LEVEL)) $(if $(MUTE),--mute)

# Check the volume control.
volume:
	$(SIM) -o volume.vvp test_volume.v volume.v
	vvp -n volume.vvp

# Check the mute control.
mute:
	$(SIM) -o mute.vvp test_mute.v mute_control.v
	vvp -n mute.vvp

clean:
	rm -f *.vvp *.vcd *.hex tune.wav heard.wav
