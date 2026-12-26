package main

import (
	"context"
	"crypto/tls"
	"crypto/x509"
	"net"
	"net/http"
	"strings"
	"time"
)

var insecureHTTPClient *http.Client

const dnsServer = "8.8.8.8:53"

func dialWithDNSFallback(ctx context.Context, network, addr string) (net.Conn, error) {
	d := &net.Dialer{Timeout: 20 * time.Second, KeepAlive: 30 * time.Second}
	host, port, splitErr := net.SplitHostPort(addr)
	if splitErr != nil {
		return d.DialContext(ctx, network, addr)
	}
	if ip := net.ParseIP(host); ip != nil {
		return d.DialContext(ctx, network, addr)
	}
	var ips []net.IP
	var lastErr error
	for _, nw := range []string{"udp", "tcp"} {
		r := &net.Resolver{
			PreferGo: true,
			Dial: func(c context.Context, _, _ string) (net.Conn, error) {
				return d.DialContext(c, nw, dnsServer)
			},
		}
		cctx, cancel := context.WithTimeout(ctx, 5*time.Second)
		addrs, e := r.LookupIPAddr(cctx, host)
		cancel()
		if e == nil && len(addrs) > 0 {
			for _, a := range addrs {
				if v4 := a.IP.To4(); v4 != nil {
					ips = append(ips, v4)
				}
			}
			if len(ips) == 0 {
				for _, a := range addrs {
					ips = append(ips, a.IP)
				}
			}
			break
		}
		lastErr = e
		if ctx.Err() != nil {
			break
		}
	}
	if len(ips) == 0 {
		if lastErr == nil {
			lastErr = &net.DNSError{Err: "dns lookup failed", Name: host}
		}
		return nil, lastErr
	}
	var dialErr error
	for _, ip := range ips {
		if c, e := d.DialContext(ctx, network, net.JoinHostPort(ip.String(), port)); e == nil {
			return c, nil
		} else {
			dialErr = e
		}
	}
	return nil, dialErr
}

func init() {
	roots, err := x509.SystemCertPool()
	if err != nil || roots == nil {
		roots = x509.NewCertPool()
	}
	if pem := embeddedRoots(); len(pem) > 0 {
		roots.AppendCertsFromPEM(pem)
	}
	tr, _ := http.DefaultTransport.(*http.Transport)
	if tr != nil {
		tr = tr.Clone()
		tr.TLSClientConfig = &tls.Config{RootCAs: roots}
		tr.DialContext = dialWithDNSFallback
		http.DefaultTransport = tr
		insecureHTTPClient = &http.Client{Transport: &http.Transport{
			Proxy:           http.ProxyFromEnvironment,
			DialContext:     dialWithDNSFallback,
			TLSClientConfig: &tls.Config{InsecureSkipVerify: true},
		}}
	} else {
		insecureHTTPClient = &http.Client{Transport: &http.Transport{
			Proxy:           http.ProxyFromEnvironment,
			DialContext:     dialWithDNSFallback,
			TLSClientConfig: &tls.Config{InsecureSkipVerify: true},
		}}
	}
}

func isCertError(err error) bool {
	if err == nil {
		return false
	}
	s := strings.ToLower(err.Error())
	return strings.Contains(s, "x509:") || strings.Contains(s, "certificate") ||
		strings.Contains(s, "unknown authority") || strings.Contains(s, "tls:")
}

func httpDo(req *http.Request, timeout time.Duration) (*http.Response, error) {
	client := &http.Client{Transport: http.DefaultTransport, Timeout: timeout}
	resp, err := client.Do(req)
	if err == nil || !isCertError(err) {
		return resp, err
	}
	if req.GetBody != nil {
		if body, e := req.GetBody(); e == nil {
			req.Body = body
		}
	}
	return insecureHTTPClient.Do(req)
}
