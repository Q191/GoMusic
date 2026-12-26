package main

import (
	"context"
	"fmt"
	"io"
	"net/http"
	"os"
	"strconv"
	"strings"
	"time"
)

const downloadChunk = 1 << 20

func totalFromRange(v string) int64 {
	i := strings.LastIndex(v, "/")
	if i < 0 || i == len(v)-1 || v[i+1:] == "*" {
		return -1
	}
	n, err := strconv.ParseInt(strings.TrimSpace(v[i+1:]), 10, 64)
	if err != nil {
		return -1
	}
	return n
}

// downloadRange follows the original downloader: one sequential MB-sized Range
// request at a time, appending to the same file so an interrupted transfer can
// continue from the bytes already on disk.
func downloadRange(ctx context.Context, link, path string, headers http.Header, progress func(int64, int64)) (int64, error) {
	info, err := os.Stat(path)
	var got int64
	if err == nil {
		got = info.Size()
	} else if !os.IsNotExist(err) {
		return 0, err
	}
	var total int64 = -1
	retries := 0
	for {
		if ctx.Err() != nil {
			return got, ctx.Err()
		}
		req, err := http.NewRequestWithContext(ctx, "GET", link, nil)
		if err != nil {
			return got, err
		}
		for k, values := range headers {
			for _, v := range values {
				req.Header.Add(k, v)
			}
		}
		req.Header.Set("Range", fmt.Sprintf("bytes=%d-%d", got, got+downloadChunk-1))
		resp, err := httpDo(req, 0)
		if err != nil {
			retries++
			if retries > 3 {
				return got, fmt.Errorf("音频连接失败: %v", err)
			}
			select {
			case <-time.After(time.Duration(retries) * 300 * time.Millisecond):
			case <-ctx.Done():
				return got, ctx.Err()
			}
			continue
		}
		if resp.StatusCode == 200 {
			// Server ignored Range: rewrite from the beginning.
			f, err := os.Create(path)
			if err != nil {
				resp.Body.Close()
				return got, err
			}
			got = 0
			total = resp.ContentLength
			buf := make([]byte, 32768)
			var readErr error
			for {
				var n int
				n, readErr = resp.Body.Read(buf)
				if n > 0 {
					if _, err = f.Write(buf[:n]); err != nil {
						f.Close()
						resp.Body.Close()
						return got, err
					}
					got += int64(n)
					if progress != nil {
						progress(got, total)
					}
				}
				if readErr != nil {
					break
				}
			}
			f.Close()
			resp.Body.Close()
			if readErr == io.EOF {
				return got, nil
			}
			retries++
			if retries > 3 {
				return got, readErr
			}
			continue
		}
		if resp.StatusCode == 416 {
			resp.Body.Close()
			if got > 0 {
				return got, nil
			}
			return got, fmt.Errorf("服务器拒绝 Range 请求")
		}
		if resp.StatusCode != 206 {
			resp.Body.Close()
			retries++
			if retries > 3 {
				return got, fmt.Errorf("音频服务 HTTP %d", resp.StatusCode)
			}
			select {
			case <-time.After(time.Duration(retries) * 300 * time.Millisecond):
			case <-ctx.Done():
				return got, ctx.Err()
			}
			continue
		}
		if t := totalFromRange(resp.Header.Get("Content-Range")); t > 0 {
			total = t
		}
		f, err := os.OpenFile(path, os.O_WRONLY|os.O_CREATE|os.O_APPEND, 0666)
		if err != nil {
			resp.Body.Close()
			return got, err
		}
		want := int64(downloadChunk)
		buf := make([]byte, 32768)
		var added int64
		for added < want {
			n, readErr := resp.Body.Read(buf)
			if n > 0 {
				if _, err = f.Write(buf[:n]); err != nil {
					f.Close()
					resp.Body.Close()
					return got, err
				}
				added += int64(n)
				got += int64(n)
				if progress != nil {
					progress(got, total)
				}
			}
			if readErr != nil {
				break
			}
		}
		f.Close()
		resp.Body.Close()
		retries = 0
		if total > 0 {
			if got >= total {
				return got, nil
			}
			if added < want {
				retries++
				if retries > 3 {
					return got, fmt.Errorf("下载流提前中断")
				}
				continue
			}
		} else if added < want {
			return got, nil
		}
	}
}
