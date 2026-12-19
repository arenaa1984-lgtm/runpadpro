package main

import "testing"

func TestProvider(t *testing.T) {
	for _, c := range []struct {
		r []string
		w string
	}{{[]string{"9198 | x"}, "kaz"}, {[]string{"50482 | x"}, "kaz"}, {[]string{"58172 | x"}, "fre"}, {[]string{"43606 | x"}, "fre"}, {[]string{"9198 58172 | x"}, "unknown"}, {[]string{"1234 | x"}, "unknown"}, {nil, "unknown"}} {
		if g := providerForAS(c.r); g != c.w {
			t.Errorf("%v: %s != %s", c.r, g, c.w)
		}
	}
}
