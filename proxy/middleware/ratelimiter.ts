import { type Request, type Response, type NextFunction } from "express";
import redis from "../redis/redisClient.js";

export const rateLimiter = async (req: Request, res: Response, next: NextFunction) => {
    const clientIp = req.ip;
    const reidsKey = `rate-limit:${clientIp}`;
    const currentCount = await redis.incr(reidsKey);
    if (currentCount === 1) {
        await redis.expire(reidsKey, 60);
    }
    console.log(`IP: ${clientIp}, Count: ${currentCount}`);
    if (currentCount > 10) {
        return res.status(429).json({ error: 'Too many requests, please try again later.' });
    }
    next();
};