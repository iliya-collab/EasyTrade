local M = {}

M.meta = {
    version     = 1,
    author      = "iliya",
    name        = "EMA",
    outputs     = 1,
    target      = "price",

    period      = 14,
    tf          = "1",
    instrument  = "spot:BTCUSDT",
}

M.meta.description = string.format(
    "EMA(%d) on %s @ %s — exponential moving average, seeded with the SMA of the first %d values.",
    M.meta.period, M.meta.instrument, M.meta.tf, M.meta.period
)

M.display = {
    lines = { { name = "EMA", color = "#2962ff" } },
}

function M.new(params)

    local period = params.period or M.meta.period
    local tf = params.tf or M.meta.tf
    local instrument = params.instrument or M.meta.instrument

    if type(period) ~= "number" or period < 1 or period ~= math.floor(period) then
        error("EMA: period must be a positive integer")
    end

    if type(tf) ~= "string" or tf == "" then
        error("EMA: tf must be defined")
    end

    if type(instrument) ~= "string" or instrument == "" then
        error("EMA: instrument must be defined")
    end

    local alpha = 2 / (period + 1)

    local self = {
        ema    = nil,    -- EMA по последнему закрытому бару
        sum    = 0.0,    -- сумма для начального SMA
        count  = 0,
        result = nil
    }

    function self:period()     return period     end
    function self:tf()         return tf         end
    function self:instrument() return instrument end

    function self:attach(series, bars)
        self.series, self.bars = series, bars
    end

    function self:attachSource(series)
        self.source = series
    end

    -- цена или значение источника; nil, пока источник не прогрелся
    local function input(bar)
        if not self.source then
            return bar.close
        end
        if self.source:valid(0, 0) then
            return self.source:get(0, 0)
        end
        return nil
    end

    -- что получится с учетом x; состояние не меняется
    local function calc(x)
        if self.ema then
            return self.ema + alpha * (x - self.ema)
        end
        if self.count + 1 >= period then
            return (self.sum + x) / period
        end
        return nil
    end

    -- только закрытый бар
    function self:update(bar)
        local x = input(bar)
        if not x then
            self.result = nil
            return
        end

        self.result = calc(x)

        if self.result then
            self.ema = self.result
        else
            self.sum = self.sum + x
            self.count = self.count + 1
        end
    end

    -- формирующийся бар
    function self:peek(bar)
        local x = input(bar)
        self.result = x and calc(x) or nil
    end

    function self:ready()  return self.result ~= nil end
    function self:value(i) return self.result end

    function self:reset()
        self.ema, self.sum, self.count, self.result = nil, 0.0, 0, nil
    end

    return self
end

return M
