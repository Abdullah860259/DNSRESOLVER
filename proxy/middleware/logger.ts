import express, {type Request, type Response, type NextFunction} from "express";

export const logger = (req: Request, res: Response, next: NextFunction) => {
    console.log(`${req.method} ${req.url} at ${new Date().toISOString()}`);
    next();
}