import os
import numpy as np
import torch


class TorchRealFixedPtTensor:
    def __init__(self, bit_patt, frac_bits):
        self.bit_patt = bit_patt
        self.frac_bits = frac_bits
        
    @classmethod
    def from_floats(cls, floats, frac_bits):
        bps = torch.round(floats*2**frac_bits).to(torch.int32)
        return cls(bps, frac_bits)

    @classmethod
    def from_np_floats(cls, floats, frac_bits, device):
        bps = np.round(floats*2**frac_bits).astype(np.int32)
        return cls(torch.tensor(bps, dtype=torch.int32, device=device), frac_bits)

    def __add__(self, other):
        return type(self)(
            self.bit_patt + other.bit_patt, self.frac_bits
        )
    
    def __sub__(self, other):
        return type(self)(
            self.bit_patt - other.bit_patt, self.frac_bits
        )

    def __neg__(self):
        return type(self)(
            -self.bit_patt, self.frac_bits
        )

    def __mul__(self, other):
        result = self.bit_patt.to(torch.int64) * other.bit_patt
        bit_patt = self.shift_and_round(result)
        return type(self)(bit_patt.to(torch.int32), self.frac_bits)

    def shift_and_round(self, ans_arr):
        half_way = 1 << (self.frac_bits - 1)
        rounding = ans_arr & ((1 << self.frac_bits) - 1)
        result = ans_arr >> self.frac_bits
        result += (rounding + (result & 1) > half_way)
        return result.to(torch.int32)

    def to(self, dtype):
        if dtype == torch.float32:
            return self.bit_patt.to(dtype)/2**self.frac_bits
        else:
            raise NotImplementedError


class TorchComplexFixedPtTensor:
    def __init__(self, real, imag):
        self.real = real
        self.imag = imag

    def __add__(self, other):
        return TorchComplexFixedPtTensor(
            self.real + other.real,
            self.imag + other.imag,
        )

    def __sub__(self, other):
        return TorchComplexFixedPtTensor(
            self.real - other.real,
            self.imag - other.imag,
        )

    def __mul__(self, other):
        return TorchComplexFixedPtTensor(
            self.real * other.real - self.imag * other.imag,
            self.imag * other.real + self.real * other.imag,
        )

    def mag2(self):
        return self.real * self.real + self.imag * self.imag

    @classmethod
    def from_complexes(cls, other, frac_bits):
        return cls(
            TorchRealFixedPtTensor.from_floats(other.real, frac_bits),
            TorchRealFixedPtTensor.from_floats(other.imag, frac_bits),
        )

    @classmethod
    def from_np_complexes(cls, other, frac_bits, device):
        return cls(
            TorchRealFixedPtTensor.from_np_floats(other.real, frac_bits, device),
            TorchRealFixedPtTensor.from_np_floats(other.imag, frac_bits, device)
        )        

    @classmethod
    def from_bit_patts(cls, bit_patts, frac_bits):
        return cls(
            TorchRealFixedPtTensor(bit_patts[0], frac_bits),
            TorchRealFixedPtTensor(bit_patts[1], frac_bits),
        )

    def to(self, dtype):
        if dtype == torch.complex64:
            return self.real.to(torch.float32) + self.imag.to(torch.float32)*1j
        raise NotImplementedError


class TorchRealFixedPtTensor64:
    max_bits: int = 64
    all_ones: int = 2**64 - 1
    def __init__(self, bit_patt, frac_bits):
        self.bit_patt = bit_patt
        self.frac_bits = frac_bits
        
    @classmethod
    def from_floats(cls, floats, frac_bits):
        bps = torch.round(floats*2**frac_bits).to(torch.int64)
        return cls(bps, frac_bits)

    @classmethod
    def from_np_floats(cls, floats, frac_bits, device):
        bps = np.round(floats*2**frac_bits).astype(np.int64)
        return cls(torch.tensor(bps, dtype=torch.int64, device=device), frac_bits)
        
    def __add__(self, other):
        return type(self)(
            self.bit_patt + other.bit_patt, self.frac_bits
        )
    
    def __sub__(self, other):
        return type(self)(
            self.bit_patt - other.bit_patt, self.frac_bits
        )

    def __neg__(self):
        return type(self)(
            -self.bit_patt, self.frac_bits
        )

    def __mul__(self, other): # "mul by subbytes"
        a = self.bit_patt
        b = other.bit_patt
        max_bits = self.max_bits
        oipi = self.all_ones
        half_max_bits = max_bits >> 1
        half_oipi = (1 << half_max_bits) - 1
        ans = [0, 0]

        # preserves the sign (but note that left shift into the sign bit is actually undefined
        low_a = (a << half_max_bits) >> half_max_bits
        hi_a = (a >> half_max_bits) + (low_a < 0) # this reinterprets any low_a occurring in upper half as sign
        
        low_b = (b << half_max_bits) >> half_max_bits
        hi_b = (b >> half_max_bits) + (low_b < 0)

        mid = low_a * low_b
        ans[0] = mid & half_oipi # mask off lower part of `mid` (actually unsigned)
        mid >>= half_max_bits # shift mid itself
        hia_lowb = hi_a * low_b
        mid_hialowb = mid + hia_lowb
        
        hib_lowa = hi_b * low_a
        mid = mid_hialowb + hib_lowa

        carry = (
            # if both are nonnegative but sum to negative, register +1
            # or if both are negative but sum to nonnegative, register -1
            # conditions are disjoint so cancellations should not occur
            ((mid < 0) & (mid_hialowb >= 0) & (hib_lowa >= 0)).to(torch.int64) -
            ((mid >= 0) & (mid_hialowb < 0) & (hib_lowa < 0)).to(torch.int64)
        )
        
        # fill upper half of the final product with low mid
        ans[0] |= (mid << half_max_bits)
        ans[1] = mid >> half_max_bits # fill the answer with high mid
        ans[1] += hi_a * hi_b + carry # add product of high to complete Cauchy product

        bit_patt = self.shift_and_round(ans)
        return type(self)(bit_patt.to(torch.int64), self.frac_bits)

    def shift_and_round(self, ans_arr):
        ans_lo = ans_arr[0];
        ans_hi = ans_arr[1];
        integer_bits = self.max_bits - self.frac_bits;
    
        rounding = ans_lo & ((1 << self.frac_bits) - 1);
        round_half_way = 1 << (self.frac_bits - 1)
        ans_lo >>= self.frac_bits;
    
        low_frac_bit_mask = self.all_ones >> integer_bits; # check if this is unsigned right shift. It should be. in Python
        low_frac_ibit_mask = self.all_ones >> self.frac_bits
        ans_lo &= low_frac_ibit_mask # clear arithmetic shift
        upper_bits_shifted_out = ans_hi & low_frac_bit_mask;
        ans_lo |= upper_bits_shifted_out << integer_bits;
        ans_lo += (rounding + (ans_lo & 1) > round_half_way).to(torch.int64); # round to even
        return ans_lo

    def to(self, dtype):
        if dtype == torch.float32 or dtype == torch.float64:
            return self.bit_patt.to(dtype)/2**self.frac_bits
        else:
            raise NotImplementedError


class TorchComplexFixedPtTensor64:
    def __init__(self, real, imag):
        self.frac_bits = real.frac_bits
        self.real = real
        self.imag = imag

    def __add__(self, other):
        return type(self)(
            self.real + other.real,
            self.imag + other.imag,
        )

    def __sub__(self, other):
        return type(self)(
            self.real - other.real,
            self.imag - other.imag,
        )

    def __mul__(self, other):
        return type(self)(
            self.real * other.real - self.imag * other.imag,
            self.imag * other.real + self.real * other.imag,
        )

    def mag2(self):
        return self.real * self.real + self.imag * self.imag

    @classmethod
    def from_complexes(cls, other, frac_bits):
        return cls(
            type(other.real).from_floats(other.real, frac_bits),
            type(other.imag).from_floats(other.imag, frac_bits),
        )

    @classmethod
    def from_np_complexes(cls, other, frac_bits, device):
        return cls(
            TorchRealFixedPtTensor64.from_np_floats(other.real, frac_bits, device),
            TorchRealFixedPtTensor64.from_np_floats(other.imag, frac_bits, device)
        )        
    
    @classmethod
    def from_bit_patts(cls, bit_patts, frac_bits):
        return cls(
            TorchRealFixedPtTensor64(bit_patts[0], frac_bits),
            TorchRealFixedPtTensor64(bit_patts[1], frac_bits),
        )
    
    def to(self, dtype):
        if dtype == torch.complex64 or dtype == torch.complex128:
            return self.real.to(torch.float64) + self.imag.to(torch.float64)*1j
        raise NotImplementedError


class MeshGridCreator(torch.nn.Module):
    def __init__(
        self,
        im_height: int = 256,
        im_width: int = 256,
        frac_bits: int = 58,
        max_bits: int = 64,
    ):
        super().__init__()
        self.im_height = im_height
        self.im_width = im_width
        self.frac_bits = frac_bits
        self.max_bits = max_bits
        if self.max_bits > 32:
            self.FPType = TorchComplexFixedPtTensor64
        else:
            self.FPType = TorchComplexFixedPtTensor

                # we need to do this part on the CPU because mps doesn't have doubles
        # however, this is not the slow part
        if im_width >= im_height:
            height_range = np.array([-0.5, 0.5])
            width_range = (im_width/im_height)*height_range
        else:
            width_range = np.array([-0.5, 0.5])
            height_range = (im_height/im_width)*width_range
        
        inc_factor_grid = np.linspace(*width_range, im_width)[:, np.newaxis] + np.linspace(*height_range, im_height)[np.newaxis, :]*1j
        inc_factor_grid_C = self.FPType.from_np_complexes(
            inc_factor_grid,
            frac_bits=self.frac_bits,
            device="cpu",
        )
        # store it as a _parameter_, which will help the tracer not complain
        self.inc_factor_grid = torch.nn.Parameter(
            data=torch.stack([inc_factor_grid_C.real.bit_patt, inc_factor_grid_C.imag.bit_patt]),
            requires_grad=False,
        )
        
        
    def forward(self, origin: "BareBitPattern", scale: "BareBitPattern"):
        # want Torch bare integer tensors as input in order for trace to be correct.
        # would use double inputs, but not supported on MPS and float32's are too imprecise
        scale_t = self.FPType.from_bit_patts([scale, torch.zeros_like(scale)], self.frac_bits)
        origin_t = self.FPType.from_bit_patts(origin, self.frac_bits)

        inc_factor_grid_C = self.FPType.from_bit_patts(self.inc_factor_grid, self.frac_bits)
        ready_points = inc_factor_grid_C * scale_t + origin_t
        return ready_points


class MandelbrotDwells(torch.nn.Module):
    def __init__(
        self,
        special_short_stop_iter: int | None = None,
        bailout: float = 4.0,
        overflow_norm_check: bool = True,
    ):
        super().__init__()
        self.special_short_stop_iter = special_short_stop_iter
        self.bailout = bailout
        self.overflow_norm_check = overflow_norm_check

    def forward(self, c):
        FPType = type(c)
        max_bits = 64 if FPType is TorchComplexFixedPtTensor64 else 32
        z = c
        dwell = torch.zeros_like(z.real.bit_patt)
        adjusted_bailout = self.bailout * 2**z.frac_bits
        if self.overflow_norm_check:
            lower_bound = 0
        else:
            lower_bound = -(1 << max_bits - 1)
        for _ in range(self.special_short_stop_iter):
            zm2 = z.mag2().bit_patt
            mask = (lower_bound <= zm2) & (zm2 <= adjusted_bailout)
            dwell += mask.to(torch.int32)
            znew = z*z + c
            z = FPType.from_bit_patts(
                    [
                        torch.where(mask, znew.real.bit_patt, z.real.bit_patt),
                        torch.where(mask, znew.imag.bit_patt, z.imag.bit_patt),
                    ],
                    frac_bits=c.frac_bits,
                )
            
        return dwell


class MandelbrotDwellRenderer(torch.nn.Module):
    def __init__(
        self,
        max_cut: int = 4647,
        mid_cut: int = 3697,
        min_cut: int = 103,
        root: float = 3.70,
        palette: np.ndarray = None,
    ):
        super().__init__()
        self.max_cut = max_cut
        self.min_cut = min_cut
        self.mid_cut = mid_cut
        self.root = root
        self.palette_t = torch.nn.Parameter(
            torch.tensor(palette, device="cpu"),
            requires_grad=False
        )
        

    def forward(self, dwellmat):
        locless = dwellmat[dwellmat < self.max_cut]

        non_set_max = locless.max()
    
        dwellmat_cutoff_above = torch.where(dwellmat <= non_set_max, dwellmat, self.max_cut).to(torch.float32)
        dwellmat_cutoff = torch.where(dwellmat >= self.min_cut, dwellmat_cutoff_above, self.min_cut - 1)
    
        dwellmat_frac = (dwellmat_cutoff-self.min_cut)/(self.mid_cut-self.min_cut)
        dwellmat_root_with_nans = dwellmat_frac**(1/self.root)
        dwellmat_root = torch.where(torch.isnan(dwellmat_root_with_nans), 0, dwellmat_root_with_nans + 1/200)
    
        dwellmat_map = torch.round(dwellmat_root*200).to(torch.int64)
        frac_reduced = self.palette_t[dwellmat_map] # pad is black; it's the interior
        return frac_reduced


class TorchMandelbrot(torch.nn.Module):
    def __init__(
        self,
        #origin: complex = -0.7436431254 + 0.1318254070*1j,
        #scale: float = 2.483e-5,
        im_height: int = 256,
        im_width: int = 256,
        max_cut: int = 4746,
        mid_cut: int = 3796,
        min_cut: int = 103,
        root: float = 3.70,
        palette: "PaddedPalette" = None,
        max_bits: int = 64,
        frac_bits: int = 58,
        special_short_stop_iter: int | None = None,
        bailout: float = 4.0,
        overflow_norm_check: bool = True,
    ):
        super().__init__()
        special_short_stop_iter = special_short_stop_iter or max_cut
        self.grid_creator = MeshGridCreator(im_height, im_width, frac_bits, max_bits)
        self.mandel_computer = MandelbrotDwells(special_short_stop_iter, bailout, overflow_norm_check)
        self.renderer = MandelbrotDwellRenderer(
            max_cut,
            mid_cut,
            min_cut,
            root,
            palette,
        )

    def forward(self, origin, scale):
        grid = self.grid_creator(origin, scale)
        dwells = self.mandel_computer(grid)
        return self.renderer(dwells)


def orig_and_scale_float_to_tensors(origin, scale, DType, device, frac_bits):
    # actually this is probably not necessary: it was only made to make the torch compiler
    # shut up about using bare Python operations like complex() or float(). But the torch
    # compiler doesn't work very well with this at all.
    scale_t = DType.from_np_complexes(
        np.array([complex(scale, 0)]), frac_bits, device=device,
    )
    origin_t = DType.from_np_complexes(np.array([origin]), frac_bits, device=device)
    origin_patts = torch.stack([origin_t.real.bit_patt, origin_t.imag.bit_patt])
    scale_patt = scale_t.real.bit_patt
    return (origin_patts, scale_patt)


def run_example(device="cpu"):
    jbh_o = -0.7436431254 + 0.1318254070*1j
    jbh_s = 2.483e-5
    origin_bare, scale_bare = orig_and_scale_float_to_tensors(
        jbh_o,
        jbh_s,
        frac_bits=58,
        device=device,
        DType=TorchComplexFixedPtTensor64,
    )
    sample_palette_path = os.path.join(__file__, "manddef.map")
    with open(sample_palette_path) as f:
        outarr = []
        for l in f.readlines():
            outarr.append([int(x) for x in l.split()])

    outcolors = np.array(outarr, dtype=np.uint8)
    outcolors_pad = np.concatenate([np.array([[32, 32, 96]]), outcolors, np.zeros([55, 3])]).astype(np.uint8)
    tm_ml = TorchMandelbrot(palette=outcolors_pad)
    tm_ml.to(device=device)
    out_im = tm_ml(origin_bare, scale_bare)
    return np.flipud( # ij vs xy coordinates
        out_im.cpu().numpy().transpose((1, 0, 2))
    )