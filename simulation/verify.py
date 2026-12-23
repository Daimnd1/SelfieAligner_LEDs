"""Rebuild-independent checks for the desktop simulator."""
from run import simulate, build_page, root

# Compare text so Windows and Unix checkouts can use different line endings.
export = (root.parent / 'Selfie-Aligner.html').read_text(encoding='utf8')
assert export == build_page(offline=True).decode('utf8'), 'Refresh the demo with python run.py --export'
for mask in range(8):
    address, data, clock, sda = simulate({'mask': mask})
    bits = ''.join(sda[i] for i in range(1,len(clock)) if clock[i-1:i+1]=='01')
    assert bits == '01000000'+'1'+format(255-32*mask,'08b')+'10'
    print(f'P7-P5 ON mask {mask:03b} -> address {address:#04x}, byte {data:#04x}')
example = '[pwm]\nfrequency_hz=1000\nmax_duty_percent=80\n[output1]\nintensity_percent=95\n[output2]\nintensity_percent=30'
r = simulate({'ini':example})
assert r[:8] == [1000,80,95,80,800,30,30,300]
print('Capped targets 80%% / 30%%. Windows sample %.1f%% / %.1f%%' % tuple(r[8:]))
partial = simulate({'previous':[1000,80,95,30],'ini':'[output2]\nintensity_percent=10'})
assert partial[:8] == [1000,80,95,80,800,10,10,100]
try:
    simulate({'ini':'[pwm]\nfrequency_hz=0'})
except ValueError as exc:
    assert 'frequency_hz' in str(exc)
else:
    raise AssertionError('Invalid frequency accepted')
print('Frame and configuration checks passed. Host timing is reported separately.')
